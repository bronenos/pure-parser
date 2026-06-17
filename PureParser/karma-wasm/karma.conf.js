config.set({
  files: (config.files || []).concat([{
    pattern: "kotlin/pure_parser*",
    included: false,
    served: true,
    watched: false,
    nocache: true,
  }]),
  proxies: Object.assign({}, config.proxies, {
    "/kotlin/": "/base/kotlin/",
  }),
});
