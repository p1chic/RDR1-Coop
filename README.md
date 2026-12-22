# RDR1-Coop

<img src="arte/historia.png" width="120" align="right" alt="">

Cooperativo para *Red Dead Redemption* (PC, Steam), hasta 4 jugadores, en la historia y en Undead Nightmare.
**Versión de prueba**: haz una copia de tus partidas guardadas antes de usarlo.

- Partidas públicas, de amigos o con invitación, por Steam y Discord.
- Enemigos, daño, caídas, objetivos y marcadores compartidos; más enemigos cuantos más jugadores.
- Compañeros en el minimapa y con su nombre encima; los invitados ven la misión y los marcadores de quien crea la partida.
- El menú de pausa no detiene el juego mientras haya otro jugador conectado (se cambia con `menu_sin_pausa=0`).
- Personaje a elegir, fuego amigo opcional.
- Menú con teclado, ratón o mando, en español, inglés, francés, alemán, italiano y portugués.
- Se actualiza solo desde las versiones publicadas aquí. Se puede apagar en el menú o con `actualizar=0`, y entonces solo avisa.

## Instalar

1. Descarga [ScriptHookRDR](https://www.nexusmods.com/reddeadredemption/mods/164) y copia `ScriptHookRDR.dll` y `dinput8.dll` junto a `RDR.exe`.
2. Descarga el zip de la última versión en *Releases* y copia `RDR1Coop.asi` y `RDR1Coop.ini` en la misma carpeta.
3. Abre el juego desde Steam, carga una partida y pulsa **F7** (o L3 + R3).

Todos necesitan la misma versión del mod y estar en el mismo modo. Las misiones las empieza quien crea la partida.

## Limitaciones conocidas

- Las cinemáticas solo las ve quien crea la partida.
- El progreso de la historia solo se guarda en la partida de quien la crea.
- Los demás ven tu personaje elegido; en tu pantalla sigues igual.

## Compilar

Con Visual Studio y Python: `compilar.bat` y `pruebas\probar.bat`, que simula el juego, Steam y Discord sin abrirlos.

## In English

Co-op for *Red Dead Redemption* (PC, Steam), up to 4 players, story and Undead Nightmare. Test version: back up your saves.
Install [ScriptHookRDR](https://www.nexusmods.com/reddeadredemption/mods/164), copy `RDR1Coop.asi` and `RDR1Coop.ini` next to `RDR.exe`, load a save and press **F7** (or L3 + R3). Everyone needs the same version and mode.

---

Hecho con ayuda de IA (Claude). No incluye archivos del juego ni de ScriptHookRDR. Sin relación con Rockstar Games ni Take-Two.
