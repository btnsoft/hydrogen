Game has 5 parts (projects) for learning hydrogen.
Each part has some new improvements:
1.
- basic Hydrogen features
- Sprite, Actor, Tween, 
- handling touch events

2.
- more solid gameplay and game classes

3.
- added scenes and buttons
- custom MyButton actor
- scenes: GameScene and MainMenuScene
- all gameplay moved to GameScene

4. 
- refactored scenes and added transitions between them
- added new GameMenu
- added custom events
- makefourcc
- class Scene is more complete

5. 
- don't have any c++ code changes
- changed data folder structure and xml file:
  - all images were moved outside of data folder
  - atlases are packed ahead of time into data/res.json.atlas with `hydrogen atlas data/res.json`
