# Sistema de Confort Térmico

Proyecto de Arquitectura Computacional desarrollado con Arduino para monitorear las condiciones del entorno y controlar el confort térmico. Integra identificación mediante RFID, validación de clave, sensores, actuadores e interfaz de usuario.

## Documento del proyecto

[Consultar informe completo en PDF](https://github.com/bCharry15/Sistema-de-Confort-Termico/blob/main/Informe%20Arquitectura%20Computacional%20-%20Sistema%20de%20Confort%20T%C3%A9rmico.pdf)

## Video de funcionamiento

[Ver demostración del sistema en Google Drive](https://drive.google.com/file/d/1nUI9FIA4gshJOjHzXRrHWA4o1gaijf7L/view?usp=sharing)

## Organización del código

| Archivo o módulo | Función |
|---|---|
| SistemaConfort.ino | Inicialización y ejecución principal. |
| Config.h | Configuración de pines y parámetros. |
| FSM | Máquina de estados que coordina el sistema. |
| Sensores | Lectura de sensores. |
| Actuadores | Control de dispositivos de salida. |
| ConfortTermico | Lógica de control del confort térmico. |
| RFIDManager | Identificación mediante tarjetas RFID. |
| Seguridad | Gestión de fallos e intentos de acceso. |
| InterfazUI | Interfaz y mensajes al usuario. |
| Doxyfile | Configuración para generar documentación con Doxygen. |

## Funcionamiento general

El usuario se identifica mediante una tarjeta RFID y una clave. Una vez autorizado, el sistema monitorea los sensores y controla los actuadores. También permite configurar el perfil, realizar pruebas manuales y gestionar alarmas.

La coordinación se realiza mediante una máquina de estados con 11 estados.
