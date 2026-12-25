# Within Reach

*Care Within Reach. Love Beyond Distance.*

Within Reach is an interactive 3D product advertisement written in C++ with OpenGL and GLUT. It shows a concept bedside station that combines physical assistance with family communication:

- **Physical Reach:** the station starts its oxygen module, dispenses a pill into a cup, lifts and swings the tray to the bedside, and shows a fingertip oximeter reading.
- **Emotional Reach:** the writing panel moves to the bedside, a handwritten message is sent to a family member's phone, and the reply appears on the panel.

All medical and communication features are visual simulations. Every value on screen is fictional demo data.

## Build and run

The project is set up for Code::Blocks on Windows with MinGW and a static freeGLUT library.

1. Keep `main.cpp`, `handwriting_data.h`, `stb_image.h` and the `assets` folder together.
2. Open `WithinReach.cbp` in Code::Blocks. The project uses the global variable `glut` to find the freeGLUT `include` and `lib` folders.
3. Press **F9** to build and run.

The project links `freeglut_static`, `glu32`, `opengl32`, `winmm` and `gdi32`, and defines `FREEGLUT_STATIC`.

Run the program from the project folder so that it can find the images in `assets`.

## Controls

| Key | Action |
|---|---|
| Space | Full demo (about 70 seconds) |
| O | Oxygen on / off |
| M | Medication delivery |
| W | Write and send a message |
| P | Open / close the writing panel |
| 1 / 2 / 3 | Front / side / top view |
| 4 | Perspective view (default) |
| 5 | Exploded view |
| Arrow keys | Rotate the camera (pan in views 1 to 3) |
| + / - | Zoom in / out |
| R | Reset |
| Esc | Quit |

## Files

| File | Content |
|---|---|
| `main.cpp` | The program |
| `handwriting_data.h` | Stroke points for the handwritten message |
| `stb_image.h` | Image loader |
| `assets/msg_cn.png`, `assets/reply_cn.png` | Chinese text images for the message and the reply |
| `assets/wood_floor.jpg` | Wood floor texture |
| `WithinReach.cbp` | Code::Blocks project file |

## References and asset sources

The numbers match the references in `main.cpp`.

1. S. Barrett, *stb_image.h* (image loader, public domain). https://github.com/nothings/stb
2. S. Kishore, *Make Me a Hanzi* (stroke data for the handwriting, Arphic Public License). https://github.com/skishore/makemeahanzi
3. GameDev.net, "A Practical Guide to Bezier Curves". https://www.gamedev.net/articles/programming/math-and-physics/practical-guide-to-bezier-curves-r3166/
4. Lighthouse3D, GLUT Tutorial, "Stroke Fonts". https://www.lighthouse3d.com/tutorials/glut-tutorial/stroke-fonts
5. ambientCG, *WoodFloor051* (wood floor texture, CC0 1.0). https://ambientcg.com/a/WoodFloor051
6. LearnOpenGL, "Blending". https://learnopengl.com/Advanced-OpenGL/Blending
7. WenQuanYi Zen Hei font (used to make the two Chinese text images). https://sourceforge.net/projects/wqy/
8. M. J. Kilgard, "Improving Shadows and Reflections via the Stencil Buffer", NVIDIA. https://cgvr.informatik.uni-bremen.de/teaching/cg_literatur/Stencil%20Buffer%20Tutorial.pdf
9. Khronos OpenGL Reference Pages, glStencilFunc and glStencilOp. https://registry.khronos.org/OpenGL-Refpages/gl4/html/glStencilFunc.xhtml and https://registry.khronos.org/OpenGL-Refpages/gl4/html/glStencilOp.xhtml

The project also draws on CST305 Computer Graphics course materials: lecture chapters 1 to 7, labs 1 to 13, and the 3DLogo, 3D Object - Texture Image and Shadow Toy examples.
