// Library tests run from the checkout, without the KLIB's synthetic npm package.
const path = require('path');
config.webpack.resolve.alias = Object.assign({}, config.webpack.resolve.alias, {
  'pureparser-js/pure_parser_bridge.js$': path.resolve(config.basePath, 'kotlin/pure_parser_bridge.js'),
});
