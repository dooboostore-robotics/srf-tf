# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). No version has been released yet.

## [Unreleased]

### Changed

- The web plugin is written in TypeScript (`viz/web/index.ts`) and built into one file, `artifacts/viz/web/srf_tf.js`, served as `/srf_tf.js` (was `/plugins/tf.js`). It looks and works as before, and needs a srf-viz with `srf_viz_web_library`.
