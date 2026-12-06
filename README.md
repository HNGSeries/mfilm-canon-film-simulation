# Dalfilm Android

Base inicial del port Android. No contiene todavía el motor de revelado ni el catálogo completo: esta base fija la estructura y el punto de entrada de la aplicación.

## Requisitos
- Android Studio reciente
- JDK 17
- Android SDK 35 o superior

## Abrir
Abrir esta carpeta desde Android Studio y sincronizar Gradle.

## Módulos previstos
- `app`: interfaz y ciclo de vida Android
- `film-model`: modelo independiente de películas y recetas
- `film-engine`: pipeline de color, LUT 3D, halación y grano
- `camera`: integración CameraX/Camera2 y detección de capacidades
- `library`: rollos, originales y revelados locales

## Estado
Milestone 0: esqueleto de app y separación inicial de responsabilidades. Aún no es una cámara funcional ni reproduce M-Film.

## Engine milestone (in progress)

The first platform-neutral pieces now include:
- Cineon coordinate encoding used to address the upstream film tables.
- FOL1 table header/size validation and a 33³ RGB table reader.
- Tetrahedral interpolation with red-fastest indexing.
- A minimal `FilmLook` model and unit tests for malformed table rejection.

This is an initial port scaffold, not yet a complete M-Film renderer. The remaining work includes verifying interpolation numerically against upstream fixtures, porting the exposure/colour stages, halation and grain, then loading the full licensed catalogue and its corresponding table assets with attribution.

## Catalogue milestone

Added a 68-stock catalogue manifest transcribed from upstream `films.py` and `filmluts.py`, plus a Kotlin lookup model. This is catalogue metadata, not the complete look data: the actual per-stock parameters and 33³ colour tables still need to be ported/packaged and verified against upstream `TABLES.txt`.
