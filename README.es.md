# better-taskbar

[English](README.md) | **Español**

Cambia el color, la opacidad y el blur de la barra de tareas de Windows 11. Sin interfaz: basta un archivo de texto.

**Consumo mínimo: el proceso en segundo plano usa alrededor de 1 MB de RAM privada y no gasta CPU apreciable en reposo.**

| `better-taskbar.exe` en reposo | Medido en Windows 11 26H2 |
|---|---|
| RAM privada | ~0,9 MB |
| RAM total en uso (incluye DLL compartidas del sistema) | ~5 MB |
| CPU | 0 ms en 6 s |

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

Requiere Windows 11 22H2 o posterior (x64). Cierra antes otros programas que cambien la barra, como TranslucentTB.

> Los archivos no están firmados y la app carga una DLL en `explorer.exe`, así que Windows o tu antivirus pueden mostrar un aviso. El ZIP lo compila GitHub Actions a partir de este código.

## Configurar

Pulsa `Win + R`, abre `%LOCALAPPDATA%\better-taskbar\config.ini`, edítalo y guarda. Los cambios se aplican al instante.

| Clave | Valores | Efecto |
|---|---|---|
| `enabled` | `0` o `1` | `0` muestra la barra original |
| `color` | `#RRGGBB` | Color de fondo |
| `opacity` | `0` a `100` | `0` transparente, `100` sólido |
| `blur` | `0` a `100` | Intensidad del desenfoque |
| `border` | `0` o `1` | `1` conserva la línea superior |

Tu color se conserva al cambiar entre tema claro y oscuro, pero Windows cambia el color del texto y los iconos. Usa un color claro con el tema claro y uno oscuro con el oscuro para que se lean bien.

## Desinstalar

Ejecuta `%LOCALAPPDATA%\better-taskbar\uninstall.cmd`. El Explorador se reiniciará y se borrará también la configuración.

## Compilar

Instala Visual Studio Build Tools 2022 con el compilador de C++ x64 y el SDK de Windows 11, y ejecuta `build.bat`. El resultado queda en `dist`.

## Cómo funciona

`better-taskbar.exe` carga `better-taskbar.dll` en el Explorador y duerme hasta que este se reinicie. La DLL usa XAML Diagnostics para localizar el fondo de la barra y cambiarlo. No es una API pensada para esto, así que una actualización de Windows podría romperlo.

## Licencia

[GPL-3.0](LICENSE).
