<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="0 0 512 512">
  <title>Where in the World</title>
  <desc>The globe from the app's top bar seen from the front: an ocean in the main color with two pale continents, each piece with a hard shadow.</desc>
  <defs>
    <linearGradient id="ocean" x1="0" y1="0" x2="1" y2="1">
      <stop stop-color="{{ icon_main }}"/>
      <stop offset="1" stop-color="{{ icon_main_end }}"/>
    </linearGradient>
  </defs>
  <!-- The globe; one hard shadow, as Hype's slides. -->
  <circle cx="256" cy="256" r="208" fill="{{ icon_shadow }}" transform="translate(0 8)"/>
  <circle cx="256" cy="256" r="208" fill="url(#ocean)"/>
  <!-- The land: the holes in the Nerd Font md-earth glyph the top bar draws. -->
  <g transform="translate(0 6)"><path fill="{{ icon_shadow }}" transform="translate(256 256) scale(0.5) translate(-416 -416) translate(0 776) scale(1 -1)" d="M662 135Q654 160 631.5 177.0Q609 194 582 194H541V319Q541 337 529.5 348.5Q518 360 500 360H250V444H332Q350 444 362.5 455.5Q375 467 375 485V569H457Q492 569 516.5 593.5Q541 618 541 651V669Q635 632 692.5 548.0Q750 464 750 360Q750 296 726.5 238.0Q703 180 662 135Z M375 30Q293 40 226.5 86.5Q160 133 121.0 204.5Q82 276 82 360Q82 397 92 434L291 235V194Q291 159 315.5 134.5Q340 110 375 110Z"/></g>
  <path fill="{{ icon_paper }}" transform="translate(256 256) scale(0.5) translate(-416 -416) translate(0 776) scale(1 -1)" d="M662 135Q654 160 631.5 177.0Q609 194 582 194H541V319Q541 337 529.5 348.5Q518 360 500 360H250V444H332Q350 444 362.5 455.5Q375 467 375 485V569H457Q492 569 516.5 593.5Q541 618 541 651V669Q635 632 692.5 548.0Q750 464 750 360Q750 296 726.5 238.0Q703 180 662 135Z M375 30Q293 40 226.5 86.5Q160 133 121.0 204.5Q82 276 82 360Q82 397 92 434L291 235V194Q291 159 315.5 134.5Q340 110 375 110Z"/>
</svg>
