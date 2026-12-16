# 🎠 3D Carousel Animation (OpenGL / FreeGLUT)

Simulación y animación 3D de un tiovivo desarrollada en C++ utilizando **OpenGL** y **FreeGLUT**. Toda la escena, las estructuras mecánicas y los modelos están construidos mediante geometría procedural, primitivas GLUT y *Display Lists* optimizadas.

---

## ⚙️ Características principales

* **Modelado procedural y mecánica animada:**
  * **Sistema de engranajes sincronizados:** Engranaje motor (10 dientes) acoplado a un engranaje principal (40 dientes) con relación de transmisión $1:4$ (`anguloMotor = -4.0 * anguloPlataforma`) y renderizado con contorno destacado mediante `glPolygonOffset`.
  * **Curva de aceleración realista:** Fase de reposo inicial (3 s), aceleración progresiva cuadrática durante 15 s y régimen de velocidad angular constante.
  * **Caballos articulados con movimiento vertical:** 8 figuras compuestas por primitivas transformadas que oscilan sinusoidalmente en altura de forma desfasada según el giro de la plataforma.
  * **Iluminación decorativa:** 24 bombillas perimetrales en el techo que alternan su estado de encendido de forma sincronizada tras el arranque.
* **Sistema multicámara automático (ciclo cada 45 segundos):**
  1. **Cámara orbital exterior:** Trayectoria circular alrededor del tiovivo con oscilación suave en altura.
  2. **Cámara en primera persona (POV):** Situada sobre uno de los caballos, acompañando tanto el giro de la plataforma como el movimiento vertical del propio caballo.
  3. **Cámara de detalle mecánico:** Enfoque cercano con desplazamiento lateral oscilante sobre el engranaje motor y la transmisión.

---
