module.exports = {
    flowFile: 'flows.json',
    uiPort: process.env.PORT || 1880,
    uiHost: "0.0.0.0",
    logging: {
        console: {
            level: "info",
            metrics: false,
            audit: false
        }
    },
    exportGlobalContextKeys: false
};
