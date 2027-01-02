# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). No version has been released yet.

## [Unreleased]

### Fixed

- Web: the axes of a tilted TF frame (the links of an arm, a camera) are drawn at their place and in their direction; roll and pitch were left out along the whole chain.
- Web: a robot whose root link is not `base_link` (an arm fixed to `world`) is drawn at the place of its root in TF, as in Qt; it was drawn at the origin of the map.

### Changed

- The texts of the viewer plugins are in `configs/lang/` (were in `artifacts/lang/`). A plugin gives the folder to the viewer (`add_lang` of srf-viz), so they are read at start and not built in.
- Qt: as in the web, the plugin puts the switches Visual, Collision, Axes and Joint axes above the views and no panel. The frame tree comes with the id `tf_frames` instead of `tf`.
- The web plugin is classes, one file each (`viz/web/front/`: `TfPlugin.ts`, `TfAxes.ts`, `RobotModel3d.ts` …), and `index.ts` exports `PluginDefinition`s (needs the srf-viz with them). What it draws is the same.
- The web plugin is written in TypeScript (`viz/web/front/index.ts`) and built into one file, `artifacts/viz/web/srf_tf.js`, served as `/srf_tf.js` (was `/plugins/tf.js`). It looks and works as before, and needs a srf-viz with `srf_viz_web_library`.
