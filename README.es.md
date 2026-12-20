# better-taskbar

[English](README.md) | **Español**

Cambia el color, la opacidad y el blur de la barra de tareas de Windows 11. Sin interfaz: basta un archivo de texto.

**Blur con un color personalizado**

![Barra de tareas con blur y un color oscuro translúcido](docs/screenshots/blur-color.png)

**Solo blur**

![Barra de tareas con blur y sin color](docs/screenshots/blur.png)

**Totalmente transparente**

![Barra de tareas totalmente transparente](docs/screenshots/transparent.png)

## Consumo de recursos

**Consumo mínimo: el proceso en segundo plano usa alrededor de 1 MB de RAM privada y no gasta CPU apreciable en reposo.**

| `better-taskbar.exe` en reposo | Medido en Windows 11 26H2 |
|---|---|
| Memoria privada (reservada) | ~0,9 MB |
| RAM total en uso (incluye DLL compartidas del sistema) | ~5 MB |
| CPU | 0 ms en 6 s |

![Administrador de tareas con better-taskbar.exe al 0 % de CPU y 0,5 MB de memoria](docs/screenshots/task-manager.png)

El Administrador de tareas muestra una cifra menor porque solo cuenta la memoria privada que está en la RAM en ese momento, mientras que la tabla recoge toda la memoria privada reservada por el proceso.

Es C++ nativo, sin frameworks ni runtime que instalar, y duerme hasta que hace falta. La DLL cargada en el Explorador usa algo más de memoria allí, no incluida en estas cifras.

## Estado

Versión inicial: funciona, pero se ha probado en un solo equipo (Windows 11 26H2, un monitor). Falta probar:

- Otras versiones de Windows 11 (desde 22H2) y otros equipos.
- Varios monitores.
- La desinstalación en un equipo real.

Si lo pruebas en alguno de estos casos, cuenta el resultado en [Issues](../../issues).

## Instalar

1. Descarga `better-taskbar.zip` desde [Releases](../../releases/latest).
2. Extrae el ZIP completo.
3. Haz doble clic en `install.cmd`.

No necesita permisos de administrador y arranca con Windows. Para actualizar, repite los pasos con la nueva versión: tu configuración se conserva y el Explorador se reinicia.

Requiere Windows 11 22H2 o posterior (x64). Cierra antes otros programas que cambien la barra, como TranslucentTB. El instalador y los comentarios de `config.ini` están en inglés.

> Los archivos no están firmados y la app carga una DLL en `explorer.exe`, así que Windows o tu antivirus pueden mostrar un aviso. El ZIP lo compila GitHub Actions a partir de este código.

## Configurar

Pulsa `Win + R`, abre `%LOCALAPPDATA%\better-taskbar\config.ini`, edítalo y guarda. Los cambios se aplican al instante.

| Clave | Valores | Efecto |
|---|---|---|
| `enabled` | `0` o `1` | `0` muestra la barra original |
| `color_light` | `#RRGGBB` | Color de fondo con el tema claro |
| `color_dark` | `#RRGGBB` | Color de fondo con el tema oscuro |
| `color` | `#RRGGBB` | Se usa si falta alguno de los dos anteriores |
| `opacity` | `0` a `100` | `0` transparente, `100` sólido |
| `blur` | `0` a `100` | Intensidad del desenfoque |
| `border` | `0` o `1` | `1` conserva la línea superior |

El color cambia solo con el tema de Windows. Windows también cambia el color del texto y los iconos, así que un color claro con el tema claro y uno oscuro con el oscuro se leen bien.

¿Actualizas desde la 0.1.0? Tu `color` sigue valiendo para ambos temas hasta que añadas `color_light` y `color_dark`.

## Desinstalar

Ejecuta `%LOCALAPPDATA%\better-taskbar\uninstall.cmd`. El Explorador se reiniciará y se borrará también la configuración.

## Compilar

Instala Visual Studio Build Tools 2022 con el compilador de C++ x64 y el SDK de Windows 11, y ejecuta `build.bat`. El resultado queda en `dist`.

## Cómo funciona

`better-taskbar.exe` carga `better-taskbar.dll` en el Explorador y duerme hasta que este se reinicie. La DLL usa XAML Diagnostics para localizar el fondo de la barra y cambiarlo. No es una API pensada para esto, así que una actualización de Windows podría romperlo.

## Licencia

[GPL-3.0](LICENSE).
