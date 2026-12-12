// Builds everything Where in the World reads at runtime from open datasets,
// so the app itself needs no network and no Node. Run through bin/build-data;
// the output under src/ is committed.
//
//   src/data/places.json        countries and water bodies, with facts
//   src/data/world.bin          triangles, border lines and hit-test rings
//   src/i18n/places/<code>.json country names per Omarchy language
//   src/flags/<cca2>.svg        flags
//   src/sounds/*.wav            answer sounds, synthesised here
import { createRequire } from 'node:module'
import { mkdirSync, writeFileSync, readFileSync, copyFileSync, rmSync, existsSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import * as topojson from 'topojson-client'
import { geoArea, geoBounds } from 'd3-geo'
import earcut from 'earcut'
import polylabel from 'polylabel'

const require = createRequire(import.meta.url)
const here = path.dirname(fileURLToPath(import.meta.url))
const root = path.resolve(here, '../..')
const src = path.join(root, 'src')

const t50 = require('world-atlas/countries-50m.json')
const t10 = require('world-atlas/countries-10m.json')
const countries = require('world-countries/countries.json')
const populations = require('country-json/src/country-by-population.json')
const marine = JSON.parse(readFileSync(path.join(here, 'marine.json'), 'utf8'))
const waterFacts = JSON.parse(readFileSync(path.join(here, 'water-facts.json'), 'utf8'))

// Cells are this many degrees square. Every triangle sits inside one cell, so
// no triangle is big enough to visibly bend wrong on the globe, and the seams
// the app projects across (180° and, for the Pacific view, 10°W) are always
// cell edges.
const CELL = 2
// Border lines get a vertex at least this often, so long straight borders
// (the 49th parallel) curve properly on the globe.
const LINE_STEP = 1

// --- Places -----------------------------------------------------------------

function regionsFor(c) {
  if (c.cca3 === 'RUS') return ['europe', 'asia']
  switch (c.region) {
    case 'Africa': return ['africa']
    case 'Asia': return ['asia']
    case 'Europe': return ['europe']
    case 'Oceania': return ['oceania']
    case 'Antarctic': return ['antarctica']
    case 'Americas': return [c.subregion === 'South America' ? 'south-america' : 'north-america']
  }
  return []
}

// country-json names a few countries differently from world-countries.
const POPULATION_ALIAS = {
  Fiji: 'Fiji Islands',
  'Republic of the Congo': 'Congo',
  'DR Congo': 'The Democratic Republic of Congo',
  'Vatican City': 'Holy See (Vatican City State)',
  Micronesia: 'Micronesia, Federated States of',
  Türkiye: 'Turkey',
  'Timor-Leste': 'East Timor',
  'São Tomé and Príncipe': 'Sao Tome and Principe',
  Czechia: 'Czech Republic',
  Macau: 'Macao',
}
const populationByName = new Map(populations.map((p) => [p.country, p.population]))

const byCcn3 = new Map(countries.filter((c) => c.ccn3).map((c) => [String(Number(c.ccn3)), c]))
const byCca3 = new Map(countries.map((c) => [c.cca3, c]))

// Shapes Natural Earth draws without an ISO code. Kosovo is its own place;
// Northern Cyprus and Somaliland are drawn as part of the UN-recognised
// countries around them.
const UNCODED = { Kosovo: 'UNK', 'N. Cyprus': 'CYP', Somaliland: 'SOM' }

function countryForFeature(f) {
  if (f.id !== undefined && byCcn3.has(String(Number(f.id)))) return byCcn3.get(String(Number(f.id)))
  const alias = UNCODED[f.properties.name]
  return alias ? byCca3.get(alias) : null
}

// --- Geometry helpers ---------------------------------------------------------

function polygonsOf(geometry) {
  if (!geometry) return []
  if (geometry.type === 'Polygon') return [geometry.coordinates]
  if (geometry.type === 'MultiPolygon') return geometry.coordinates
  return []
}

// Drops the closing point and repeated points, so rings are plain loops.
function cleanRing(ring) {
  const out = []
  for (const p of ring) {
    const q = out[out.length - 1]
    if (!q || q[0] !== p[0] || q[1] !== p[1]) out.push([p[0], p[1]])
  }
  if (out.length > 1 && out[0][0] === out[out.length - 1][0] && out[0][1] === out[out.length - 1][1]) out.pop()
  return out
}

// A few rings (Russia's far east, Fiji, the Arctic Ocean) run across the
// antimeridian. Each ring is unwrapped so its longitudes are continuous; a
// ring that circles a pole is closed through that pole; then the polygon is
// cut back into the -180..180 range in up to three shifted copies.
function splitAtAntimeridian(rings) {
  const crosses = rings.some((ring) => ring.some((p, i) => Math.abs(p[0] - ring[(i + 1) % ring.length][0]) > 180))
  if (!crosses) return [rings]
  const unwrapped = rings.map((ring) => {
    const out = [[ring[0][0], ring[0][1]]]
    for (let i = 1; i < ring.length; i++) {
      const prev = out[i - 1][0]
      let lon = ring[i][0]
      while (lon - prev > 180) lon -= 360
      while (lon - prev < -180) lon += 360
      out.push([lon, ring[i][1]])
    }
    const drift = out[out.length - 1][0] - out[0][0]
    let closing = ring[0][0]
    while (closing - out[out.length - 1][0] > 180) closing -= 360
    while (closing - out[out.length - 1][0] < -180) closing += 360
    if (Math.abs(closing - out[0][0]) > 180) {
      // Circles a pole: walk out to the pole and back along it.
      const pole = out.reduce((s, p) => s + p[1], 0) / out.length > 0 ? 90 : -90
      const last = out[out.length - 1][0]
      out.push([last, pole], [out[0][0], pole])
    }
    void drift
    return out
  })
  const pieces = []
  for (const shift of [-720, -360, 0, 360, 720]) {
    const piece = unwrapped.map((ring) =>
      clipHalf(clipHalf(ring.map((p) => [p[0] + shift, p[1]]), 0, -180, true), 0, 180, false))
    if (piece[0].length >= 3 && Math.abs(ringArea(piece[0])) > 1e-9) pieces.push(piece.filter((r) => r.length >= 3))
  }
  seamSplits++
  return pieces
}
let seamSplits = 0

// Every polygon of a geometry, cleaned and cut at the antimeridian.
function polygonsReady(geometry) {
  return polygonsOf(geometry)
    .map((poly) => poly.map(cleanRing).filter((r) => r.length >= 3))
    .filter((rings) => rings.length)
    .flatMap(splitAtAntimeridian)
}

// Sutherland-Hodgman against one axis-aligned half-plane.
function clipHalf(ring, axis, value, keepGreater) {
  const out = []
  const n = ring.length
  if (!n) return out
  const inside = (p) => (keepGreater ? p[axis] >= value : p[axis] <= value)
  for (let i = 0; i < n; i++) {
    const cur = ring[i], prev = ring[(i + n - 1) % n]
    const ci = inside(cur), pi = inside(prev)
    if (ci) {
      if (!pi) out.push(intersect(prev, cur, axis, value))
      out.push(cur)
    } else if (pi) {
      out.push(intersect(prev, cur, axis, value))
    }
  }
  return out
}

function intersect(a, b, axis, value) {
  const t = (value - a[axis]) / (b[axis] - a[axis])
  const p = [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]
  p[axis] = value
  return p
}

function ringBounds(ring) {
  let x0 = Infinity, y0 = Infinity, x1 = -Infinity, y1 = -Infinity
  for (const [x, y] of ring) {
    if (x < x0) x0 = x
    if (x > x1) x1 = x
    if (y < y0) y0 = y
    if (y > y1) y1 = y
  }
  return [x0, y0, x1, y1]
}

function ringArea(ring) {
  let a = 0
  for (let i = 0, n = ring.length; i < n; i++) {
    const p = ring[i], q = ring[(i + 1) % n]
    a += p[0] * q[1] - q[0] * p[1]
  }
  return a / 2
}

// --- Mesh accumulation --------------------------------------------------------

const mesh = { lonlat: [], place: [], cellLon: [], tris: [] }

// Cuts one polygon (outer ring plus holes) into cell pieces and triangulates
// each piece. Pieces never share vertices, so every vertex knows which cell
// it belongs to and the app can wrap longitudes across a seam per cell.
function addPolygon(rings, placeIndex) {
  const [x0, y0, x1, y1] = ringBounds(rings[0])
  const c0 = Math.floor(x0 / CELL), c1 = Math.ceil(x1 / CELL)
  const r0 = Math.floor(y0 / CELL), r1 = Math.ceil(y1 / CELL)
  for (let c = c0; c < c1; c++) {
    const lx = c * CELL, hx = lx + CELL
    const column = []
    for (const ring of rings) column.push(clipHalf(clipHalf(ring, 0, lx, true), 0, hx, false))
    if (column[0].length < 3) continue
    const [, cy0, , cy1] = ringBounds(column[0])
    for (let r = Math.max(r0, Math.floor(cy0 / CELL)); r < Math.min(r1, Math.ceil(cy1 / CELL)); r++) {
      const ly = r * CELL, hy = ly + CELL
      const piece = column.map((ring) => clipHalf(clipHalf(ring, 1, ly, true), 1, hy, false))
      if (piece[0].length < 3 || Math.abs(ringArea(piece[0])) < 1e-12) continue
      const flat = [], holes = []
      piece.forEach((ring, i) => {
        if (ring.length < 3) return
        if (i > 0) holes.push(flat.length / 2)
        for (const p of ring) flat.push(p[0], p[1])
      })
      const tri = earcut(flat, holes.length ? holes : null, 2)
      if (!tri.length) continue
      const base = mesh.place.length
      for (let i = 0; i < flat.length; i += 2) {
        mesh.lonlat.push(flat[i], flat[i + 1])
        mesh.place.push(placeIndex)
        mesh.cellLon.push(lx + CELL / 2)
      }
      for (const i of tri) mesh.tris.push(base + i)
    }
  }
}

const lines = { lonlat: [], segs: [], waterStart: 0 }

function addLine(points) {
  if (points.length < 2) return
  let prev = null
  for (const p of points) {
    // A border running over the antimeridian starts again on the other side.
    if (prev && Math.abs(p[0] - prev[0]) > 180) prev = null
    if (prev) {
      // Long edges are split so they bend with the projection.
      const steps = Math.max(1, Math.ceil(Math.max(Math.abs(p[0] - prev[0]), Math.abs(p[1] - prev[1])) / LINE_STEP))
      for (let s = 1; s <= steps; s++) {
        const t = s / steps
        const a = lines.lonlat.length / 2 - 1
        lines.lonlat.push(prev[0] + (p[0] - prev[0]) * t, prev[1] + (p[1] - prev[1]) * t)
        lines.segs.push(a, a + 1)
      }
    } else {
      lines.lonlat.push(p[0], p[1])
    }
    prev = p
  }
}

// --- Build ----------------------------------------------------------------------

console.log('Collecting shapes')
const f50 = topojson.feature(t50, t50.objects.countries).features
const f10 = topojson.feature(t10, t10.objects.countries).features

const shapesByCca3 = new Map()   // cca3 -> features
const otherLand = []              // land that is not a known place
for (const f of f50) {
  const c = countryForFeature(f)
  if (c) (shapesByCca3.get(c.cca3) ?? shapesByCca3.set(c.cca3, []).get(c.cca3)).push(f)
  else otherLand.push(f)
}
// Natural Earth draws some overseas territories as part of their country:
// French Guiana, Guadeloupe, Martinique, Réunion and Mayotte as France,
// Svalbard and Jan Mayen as Norway, and Bonaire, Saba and Sint Eustatius as
// the Netherlands. Clicking French Guiana must not say France, so each
// island or landmass inside one of these boxes becomes its own territory.
const TERRITORY_BOXES = {
  FRA: [
    ['GUF', [-55, 1.5, -51, 6.5]],
    ['GLP', [-62, 15.7, -60.9, 16.6]],
    ['MTQ', [-61.3, 14.3, -60.7, 15]],
    ['REU', [55, -21.5, 56, -20.8]],
    ['MYT', [44.9, -13.1, 45.4, -12.5]],
  ],
  NOR: [
    ['SJM', [-10, 70.5, -7, 71.5]],
    ['SJM', [10, 74, 35, 81]],
  ],
  NLD: [
    ['BES', [-68.5, 11.9, -68.1, 12.4]],
    ['BES', [-63.4, 17.4, -62.8, 17.8]],
  ],
}
for (const [parent, boxes] of Object.entries(TERRITORY_BOXES)) {
  const inBox = (poly, [x0, y0, x1, y1]) => {
    const [a, b, c, d] = ringBounds(poly[0])
    return a >= x0 && b >= y0 && c <= x1 && d <= y1
  }
  const kept = []
  const split = new Map()
  for (const f of shapesByCca3.get(parent)) {
    const stay = []
    for (const poly of polygonsOf(f.geometry)) {
      const hit = boxes.find(([, box]) => inBox(poly, box))
      if (hit) (split.get(hit[0]) ?? split.set(hit[0], []).get(hit[0])).push(poly)
      else stay.push(poly)
    }
    kept.push({ ...f, geometry: { type: 'MultiPolygon', coordinates: stay } })
  }
  for (const cca3 of new Set(boxes.map(([id]) => id))) {
    if (!split.has(cca3)) throw new Error(`No shape for ${cca3} inside ${parent}`)
    if (!byCca3.has(cca3)) throw new Error(`No facts for ${cca3}`)
  }
  shapesByCca3.set(parent, kept)
  for (const [cca3, coordinates] of split) {
    shapesByCca3.set(cca3, [{ type: 'Feature', id: byCca3.get(cca3).ccn3, properties: { name: byCca3.get(cca3).name.common }, geometry: { type: 'MultiPolygon', coordinates } }])
  }
  console.log(`  split from ${parent}: ${[...split.keys()].join(', ')}`)
}
// Small countries the 50m set leaves out come from the 10m set.
const supplemented = []
for (const f of f10) {
  const c = countryForFeature(f)
  if (!c || shapesByCca3.has(c.cca3) || !c.capital?.length) continue
  shapesByCca3.set(c.cca3, [f])
  supplemented.push(c.name.common)
}
console.log(`  ${shapesByCca3.size} countries with shapes, ${supplemented.length} from 1:10m: ${supplemented.join(', ')}`)
console.log(`  no shape (not on the map): ${countries.filter((c) => !shapesByCca3.has(c.cca3)).map((c) => c.name.common).join(', ')}`)

const places = [{ id: 'land', kind: 'land', name: 'Land' }]
const countryPlaces = [...shapesByCca3.keys()]
  .map((cca3) => byCca3.get(cca3))
  .sort((a, b) => a.name.common.localeCompare(b.name.common))

for (const c of countryPlaces) {
  const name = c.name.common
  const population = populationByName.get(POPULATION_ALIAS[name] ?? name) ?? null
  const feats = shapesByCca3.get(c.cca3)
  const polys = feats.flatMap((f) => polygonsOf(f.geometry))
  // Label on the largest landmass, at its most interior point.
  let best = null, bestArea = -1
  for (const p of polys) {
    const a = geoArea({ type: 'Polygon', coordinates: p })
    if (a < 2 * Math.PI && a > bestArea) { bestArea = a; best = p }
  }
  const label = best ? polylabel(best, 0.05) : c.latlng.slice().reverse()
  const totalArea = polys.reduce((s, p) => {
    const a = geoArea({ type: 'Polygon', coordinates: p })
    return s + (a < 2 * Math.PI ? a : 0)
  }, 0)
  const regions = regionsFor(c)
  places.push({
    id: c.cca3,
    kind: 'country',
    name,
    official: c.name.official,
    cca2: c.cca2.toLowerCase(),
    capitals: c.capital ?? [],
    regions,
    subregion: c.subregion || c.region,
    population,
    area: c.area ?? null,
    currencies: Object.entries(c.currencies ?? {}).map(([code, v]) => ({ code, name: v.name, symbol: v.symbol ?? '' })),
    borders: (c.borders ?? []).filter((b) => shapesByCca3.has(b)),
    unMember: !!c.unMember,
    independent: !!c.independent,
    // Quizzes ask about countries: the UN members and the three states most
    // geography quizzes add (Kosovo, Taiwan, Palestine), 197 in all, plus
    // French Guiana, a part of France that fills its own stretch of South
    // America's mainland. Other territories are on the map and in Explore,
    // but never asked.
    quiz: !!(c.capital?.length) && regions.length > 0 && !regions.includes('antarctica')
      && (c.independent || c.unMember || ['UNK', 'TWN', 'PSE', 'GUF'].includes(c.cca3)),
    label: [round(label[0]), round(label[1])],
    size: round(totalArea * (180 / Math.PI) ** 2, 3),
  })
}

const waterIds = [...new Set(marine.map((m) => m.id))]
for (const id of waterIds) {
  const parts = marine.filter((m) => m.id === id)
  const labelled = parts.find((m) => m.showLabel) ?? parts[0]
  if (!waterFacts[id]) throw new Error(`No fact for ${id}`)
  places.push({
    id: `water:${id}`,
    kind: labelled.kind,
    name: labelled.name,
    fact: waterFacts[id],
    quiz: true,
    regions: ['water'],
    label: [round(labelled.centroid[0]), round(labelled.centroid[1])],
  })
}

const indexOf = new Map(places.map((p, i) => [p.id, i]))
if (places.length > 65535) throw new Error('Too many places for 16-bit indices')

console.log('Colouring')
// Six fills, neighbours never sharing one. Neighbours come from shared
// borders in the topology, highest degree first (Welsh-Powell).
{
  const geoms = t50.objects.countries.geometries
  const nb = topojson.neighbors(geoms)
  const adj = new Map()
  geoms.forEach((g, i) => {
    const a = countryForFeature({ id: g.id, properties: g.properties })
    if (!a) return
    for (const j of nb[i]) {
      const b = countryForFeature({ id: geoms[j].id, properties: geoms[j].properties })
      if (!b || a.cca3 === b.cca3) continue
      ;(adj.get(a.cca3) ?? adj.set(a.cca3, new Set()).get(a.cca3)).add(b.cca3)
    }
  })
  for (const p of places) if (p.kind === 'country') for (const b of p.borders) {
    ;(adj.get(p.id) ?? adj.set(p.id, new Set()).get(p.id)).add(b)
  }
  const order = places.filter((p) => p.kind === 'country').sort((a, b) => (adj.get(b.id)?.size ?? 0) - (adj.get(a.id)?.size ?? 0))
  const colourOf = new Map()
  let clashes = 0
  order.forEach((p, n) => {
    const used = new Set([...(adj.get(p.id) ?? [])].map((q) => colourOf.get(q)))
    let c = n % 6
    for (let k = 0; k < 6 && used.has(c); k++) c = (c + 1) % 6
    if (used.has(c)) clashes++
    colourOf.set(p.id, c)
    p.colour = c
  })
  places.filter((p) => p.kind !== 'country').forEach((p, n) => (p.colour = n % 6))
  console.log(`  ${clashes} neighbour clashes`)
}

console.log('Triangulating')
// Water first, so land draws over it.
// Marine areas keep only their outer rings: the Atlantic has a hole where
// the Sargasso Sea was, and it should read as one ocean.
const marineOuter = (g) => polygonsReady(g).map((rings) => rings.slice(0, 1))
for (const m of marine) {
  for (const rings of marineOuter(m.geometry)) addPolygon(rings, indexOf.get(`water:${m.id}`))
}
const waterTriCount = mesh.tris.length / 3
const landFeatures = [...otherLand.map((f) => [f, 0]), ...[...shapesByCca3].flatMap(([cca3, fs]) => fs.map((f) => [f, indexOf.get(cca3)]))]
for (const [f, placeIndex] of landFeatures) {
  for (const rings of polygonsReady(f.geometry)) addPolygon(rings, placeIndex)
}
console.log(`  ${mesh.place.length} vertices, ${mesh.tris.length / 3} triangles (${waterTriCount} water)`)

console.log('Borders')
{
  const placeOfGeom = (g) => {
    const c = countryForFeature({ id: g.id, properties: g.properties })
    return c && shapesByCca3.has(c.cca3) ? c.cca3 : `other:${g.properties.name}`
  }
  const m = topojson.mesh(t50, t50.objects.countries, (a, b) => a === b || placeOfGeom(a) !== placeOfGeom(b))
  for (const line of m.coordinates) addLine(line)
  for (const name of supplemented) {
    const c = countries.find((x) => x.name.common === name)
    for (const f of shapesByCca3.get(c.cca3)) for (const poly of polygonsOf(f.geometry)) for (const ring of poly) addLine(ring)
  }
  lines.waterStart = lines.segs.length / 2
  for (const mItem of marine) for (const poly of polygonsOf(mItem.geometry)) for (const ring of poly) addLine(ring)
  console.log(`  ${lines.lonlat.length / 2} vertices, ${lines.segs.length / 2} segments`)
}

console.log('Hit rings')
// Point-in-polygon tests run on these, so they keep full detail.
const ringsByPlace = places.map(() => [])
for (const [f, placeIndex] of landFeatures) if (placeIndex) ringsByPlace[placeIndex].push(...polygonsReady(f.geometry))
for (const m of marine) ringsByPlace[indexOf.get(`water:${m.id}`)].push(...marineOuter(m.geometry))
places.forEach((p, i) => {
  if (!ringsByPlace[i].length) return
  const all = ringsByPlace[i].flatMap((poly) => poly[0])
  p.bbox = ringBounds(all).map((v) => round(v))
})

// --- Write ----------------------------------------------------------------------

console.log('Writing')
mkdirSync(path.join(src, 'data'), { recursive: true })
writeFileSync(path.join(src, 'data/places.json'), JSON.stringify({ version: 1, places }) + '\n')

{
  // Little-endian, read with memcpy by GeoData::load.
  const chunks = []
  const u32 = (v) => { const b = Buffer.alloc(4); b.writeUInt32LE(v); chunks.push(b) }
  const f32s = (arr) => { const b = Buffer.alloc(arr.length * 4); arr.forEach((v, i) => b.writeFloatLE(v, i * 4)); chunks.push(b) }
  const u16s = (arr) => { const b = Buffer.alloc(arr.length * 2); arr.forEach((v, i) => b.writeUInt16LE(v, i * 2)); chunks.push(b); if (arr.length % 2) chunks.push(Buffer.alloc(2)) }
  const u32s = (arr) => { const b = Buffer.alloc(arr.length * 4); arr.forEach((v, i) => b.writeUInt32LE(v, i * 4)); chunks.push(b) }
  chunks.push(Buffer.from('WOWG'))
  u32(1)
  u32(places.length)
  u32(mesh.place.length); f32s(mesh.lonlat); f32s(mesh.cellLon); u16s(mesh.place)
  u32(mesh.tris.length / 3); u32(waterTriCount); u32s(mesh.tris)
  u32(lines.lonlat.length / 2); f32s(lines.lonlat)
  u32(lines.segs.length / 2); u32(lines.waterStart); u32s(lines.segs)
  for (const polys of ringsByPlace) {
    u32(polys.length)
    for (const poly of polys) {
      u32(poly.length)
      for (const ring of poly) { u32(ring.length); f32s(ring.flat()) }
    }
  }
  const bin = Buffer.concat(chunks)
  writeFileSync(path.join(src, 'data/world.bin'), bin)
  console.log(`  world.bin ${(bin.length / 1024 / 1024).toFixed(1)} MB`)
}

{
  // Country names in the languages world-countries carries, keyed by the
  // Omarchy language code. Regional variants fall back to these (pt-BR to pt).
  const codes = { ara: 'ar', ces: 'cs', deu: 'de', est: 'et', fin: 'fi', fra: 'fr', hrv: 'hr', hun: 'hu', ita: 'it', jpn: 'ja', kor: 'ko', nld: 'nl', per: 'fa', pol: 'pl', por: 'pt', rus: 'ru', slk: 'sk', spa: 'es', srp: 'sr', swe: 'sv', tur: 'tr', urd: 'ur', zho: 'zh-CN' }
  const dir = path.join(src, 'i18n/places')
  rmSync(dir, { recursive: true, force: true })
  mkdirSync(dir, { recursive: true })
  for (const [key, code] of Object.entries(codes)) {
    const names = {}
    for (const p of places) if (p.kind === 'country') {
      const t = byCca3.get(p.id).translations?.[key]?.common
      if (t && t !== p.name) names[p.id] = t
    }
    writeFileSync(path.join(dir, `${code}.json`), JSON.stringify(names, null, 0) + '\n')
  }
  console.log(`  ${Object.keys(codes).length} place-name catalogs`)
}

{
  const dir = path.join(src, 'flags')
  rmSync(dir, { recursive: true, force: true })
  mkdirSync(dir, { recursive: true })
  let bytes = 0, missing = []
  for (const p of places) if (p.kind === 'country') {
    const from = require.resolve(`flag-icons/flags/4x3/${p.cca2}.svg`)
    if (!existsSync(from)) { missing.push(p.name); continue }
    copyFileSync(from, path.join(dir, `${p.cca2}.svg`))
    bytes += readFileSync(from).length
  }
  console.log(`  flags ${(bytes / 1024).toFixed(0)} KB${missing.length ? `, missing: ${missing.join(', ')}` : ''}`)
}

writeSounds(path.join(src, 'sounds'))
await writeImagery(path.join(src, 'imagery'))
writeQrc()

console.log(`${seamSplits} polygons split at the antimeridian`)
console.log('Done')

function round(v, digits = 2) {
  const f = 10 ** digits
  return Math.round(v * f) / f
}

// --- Imagery --------------------------------------------------------------------

// NASA's Blue Marble Next Generation, July 2004, with topography and
// bathymetry: public domain, 5400 × 2700, equirectangular, so a vertex's
// longitude and latitude are its place on the image. Fetched once into
// tools/build-data/cache, which is not committed.

async function writeImagery(dir) {
  const BLUE_MARBLE = 'https://assets.science.nasa.gov/content/dam/science/esd/eo/images/bmng/bmng-topography-bathymetry/july/world.topo.bathy.200407.3x5400x2700.jpg'
  const cached = path.join(here, 'cache', 'world.topo.bathy.200407.3x5400x2700.jpg')
  if (!existsSync(cached)) {
    mkdirSync(path.dirname(cached), { recursive: true })
    const response = await fetch(BLUE_MARBLE)
    if (!response.ok) throw new Error(`Blue Marble download failed: ${response.status}`)
    writeFileSync(cached, Buffer.from(await response.arrayBuffer()))
  }
  mkdirSync(dir, { recursive: true })
  copyFileSync(cached, path.join(dir, 'earth.jpg'))
  console.log(`  satellite image ${(readFileSync(cached).length / 1024 / 1024).toFixed(1)} MB`)
}

// --- Sounds ---------------------------------------------------------------------

// Short, soft, original tones. Generated rather than sampled so there is no
// licence to track.
function writeSounds(dir) {
  mkdirSync(dir, { recursive: true })
  const rate = 44100
  const note = (freq, start, dur, gain, shape = 'sine') => ({ freq, start, dur, gain, shape })
  const sounds = {
    right: [note(659.25, 0, 0.12, 0.32), note(987.77, 0.075, 0.2, 0.3)],
    wrong: [note(207.65, 0, 0.16, 0.26, 'triangle'), note(174.61, 0.09, 0.2, 0.24, 'triangle')],
    finished: [note(523.25, 0, 0.16, 0.26), note(659.25, 0.1, 0.16, 0.26), note(783.99, 0.2, 0.16, 0.26), note(1046.5, 0.3, 0.42, 0.26)],
    best: [note(783.99, 0, 0.14, 0.24), note(1046.5, 0.09, 0.14, 0.24), note(1318.51, 0.18, 0.14, 0.24), note(1567.98, 0.27, 0.5, 0.24), note(2093, 0.36, 0.5, 0.1)],
  }
  for (const [name, notes] of Object.entries(sounds)) {
    const length = Math.ceil(Math.max(...notes.map((n) => n.start + n.dur)) * rate) + 200
    const samples = new Float32Array(length)
    for (const n of notes) {
      const s0 = Math.floor(n.start * rate), count = Math.floor(n.dur * rate)
      for (let i = 0; i < count; i++) {
        const t = i / rate
        const attack = Math.min(1, t / 0.006)
        const env = attack * Math.exp(-t * 7 / n.dur)
        const ph = 2 * Math.PI * n.freq * t
        const wave = n.shape === 'triangle' ? (2 / Math.PI) * Math.asin(Math.sin(ph)) : Math.sin(ph) + 0.18 * Math.sin(2 * ph)
        samples[s0 + i] += wave * env * n.gain
      }
    }
    const data = Buffer.alloc(44 + length * 2)
    data.write('RIFF', 0); data.writeUInt32LE(36 + length * 2, 4); data.write('WAVE', 8)
    data.write('fmt ', 12); data.writeUInt32LE(16, 16); data.writeUInt16LE(1, 20); data.writeUInt16LE(1, 22)
    data.writeUInt32LE(rate, 24); data.writeUInt32LE(rate * 2, 28); data.writeUInt16LE(2, 32); data.writeUInt16LE(16, 34)
    data.write('data', 36); data.writeUInt32LE(length * 2, 40)
    for (let i = 0; i < length; i++) data.writeInt16LE(Math.round(Math.max(-1, Math.min(1, samples[i])) * 32767), 44 + i * 2)
    writeFileSync(path.join(dir, `${name}.wav`), data)
  }
  console.log('  4 sounds')
}

// The data, flags and sounds go in their own resource file, so resources.qrc
// stays hand-written.
function writeQrc() {
  const files = [
    'data/places.json', 'data/world.bin',
    ...readdir('i18n/places'), ...readdir('flags'), ...readdir('sounds'), ...readdir('imagery'),
  ]
  const xml = ['<!-- Generated by bin/build-data. -->', '<RCC>', '    <qresource prefix="/">',
    ...files.map((f) => `        <file>${f}</file>`), '    </qresource>', '</RCC>', ''].join('\n')
  writeFileSync(path.join(src, 'data.qrc'), xml)
}

function readdir(rel) {
  return require('node:fs').readdirSync(path.join(src, rel)).sort().map((f) => `${rel}/${f}`)
}
