// Bauen: npm i ol@10.11.0 ol-mapbox-style@13.12.1 esbuild, dann
// esbuild karte.js --bundle --minify --format=iife --global-name=OLK --target=es2020 --legal-comments=eof --outfile=../src/vendor/ol-karte.txt
// Vektorkarte ohne WebGL: OpenLayers zeichnet denselben Stil (OpenFreeMap „Liberty“, wie im Tourplan) mit Canvas.
export { default as Map } from 'ol/Map.js';
export { default as View } from 'ol/View.js';
export { default as Overlay } from 'ol/Overlay.js';
export { fromLonLat, toLonLat } from 'ol/proj.js';
export { boundingExtent } from 'ol/extent.js';
export { defaults as interactions } from 'ol/interaction/defaults.js';
export { apply } from 'ol-mapbox-style';
