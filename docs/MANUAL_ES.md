# TamaPoke: texto del manual (español)

> **Editor notes (English, not for printing).** Source text for two printed pieces, checked against firmware
> **v4.20** (main `6cfb542`, 2026-12-10):
>
> - **Part A, quadriptych:** a double-sided sheet folded into 4 panels per side (8 panels). Each panel is about
>   60-100 words so it fits a ~A6-wide column. Panel 1 is the cover; panel 8 is the back.
> - **Part B, A6 booklet:** 12 pages of about 120-180 words each (cover + 10 content pages + back cover), with a
>   "Secretos" chapter at the end marked as spoilers.
>
> **v2 (2026-12-10):** the canvases hold the current text: shorter, round screenshots for the AMOLED-1.75
> (`docs/manual/round/`), VT323 headings, "Pokémon" for the pet. This file is the longer reference version they were
> cut from; the booklet keeps exact numbers only in chapter 2 (food).
>
> **v3 quadriptych (2026-12-10):** the quadriptych canvas is now a standalone manual in the style of a 90s digipet
> insert: 17 numbered boxes, screenshot strips with arrows, zoomed details, pixel item icons from the game and "¡OJO!"
> callouts. Its text is shorter than Part A below and is the reference for the printed sheet.
> A copy of it, with its images and look rules, is in `docs/manual/cuadriptico/`.
>
> Reader: knows Pokémon well, so types, evolution and shinies aren't explained. Board is given **fresh** (erased
> save): she sets the clock and picks the starter. Neutral Spanish, "tú". On-screen words are quoted as the Spanish
> UI shows them (`i18n.cpp`), in **bold**. The clock is set before the gift, so the manual doesn't cover it.
>
> Screenshots: `docs/manual/img/`, rendered in Spanish with the yard maps by
> `TAMAPOKE_SD_ROOT=<sd with mons + yard> RENDER_LANG=es tools/render/render.sh docs/manual/img <scenes>`.
> Print layouts (Claude Design canvases): quadriptych https://claude.ai/artifact/K9YbBR2GbSqAj5WovjbMNs ,
> A6 booklet https://claude.ai/artifact/V1FmFXZcCHRWKF9rJrNn7p .

---

## Parte A · Cuadríptico (8 paneles)

### Panel 1 · Portada

**TamaPoke**
*Tu compañero Pokémon de bolsillo*

Cría, entrena y colecciona los 386 Pokémon de Kanto, Johto y Hoenn (con sus shinies) en una pequeña pantalla que
vive contigo. Tu Pokémon come, juega, duerme por la noche y crece en tiempo real, aunque la placa esté apagada.

Despliega para empezar.

### Panel 2 · Los botones y la batería

- **PWR**
  - Con la placa apagada: púlsalo para encenderla.
  - Pulsación corta: pasa de juego → salvapantallas → pantalla apagada → juego.
  - Mantener 4 s: apagado total. El reloj sigue en marcha y tu Pokémon también.
- **BOOT**: volver atrás. Cierra lo que esté abierto encima (un menú, un juego, una ficha).
- **Brillo:** en los ajustes (desliza hacia abajo en el patio).

**Carga:** conecta un cable USB-C. El porcentaje de batería se ve en el patio. Con poca batería la placa guarda la
partida y se apaga sola.

Si la pantalla está oscura, tócala, pulsa un botón o agita la placa para despertarla.

### Panel 3 · Primeros pasos

1. **Elige tu inicial:** Bulbasaur, Charmander o Squirtle.
2. **Toca el huevo 3 veces** y nacerá.
3. **Ponle nombre** si quieres: en su ficha (**Estado**), toca el nombre.
4. **Llévala contigo.** La placa cuenta tus pasos (en el bolsillo, en la mano o en el bolso), y caminar trae
   monedas, regalos, nuevos huevos y Pokémon salvajes.

Los demás huevos se encuentran caminando: uno cada 8.000-15.000 pasos.

### Panel 4 · El patio

El patio es la pantalla principal: tus Pokémon pasean, comen y duermen ahí. Puedes tener **dos Pokémon en casa** a la
vez.

- **Toca un Pokémon:** abre su menú.
- **Toca una caca:** la limpias.
- **Toca un regalo** (cajita con lazo): lo abres.
- **Desliza a la derecha:** la **Caja**.
- **Desliza a la izquierda:** la Pokédex.
- **Desliza hacia arriba:** tu página (medallas, pasos, insignias, colección, desbloqueos).
- **Desliza hacia abajo:** hora y ajustes.

Abajo hay tres botones: **Juegos**, **Mochila** y **Tienda**.

### Panel 5 · Cuidar a tu Pokémon

Su menú tiene:

- **Dormir / Despertar.** Dormido recupera energía.
- **Comida.** La **Baya** sencilla es gratis e infinita (+20 de comida). Las bayas de colores, la tarta y la baya
  dorada valen más. Cada familia tiene una **baya de color favorita** secreta: ¡descúbrela!
- **Cuidar** (el corazón): +20 de felicidad, gratis.
- **Estado:** su ficha (nivel, vínculo, estadísticas). Toca el nombre para cambiarlo.
- **Evolución:** aparece cuando está listo (verás un "!" sobre él).

Tres barras: **COM** (comida), **FEL** (felicidad) y **ENE** (energía). No dejes que bajen de 10.

### Panel 6 · Un día con tu Pokémon

- **De día** las barras bajan despacio. Si una baja de 15, suena una alarma de dos pitidos.
- **A las 22:00** le entra sueño. Si lo acuestas entonces, gana vínculo.
- **A las 23:00** se duerme solo y **a las 9:00** se despierta.
- De noche casi no gasta nada: puedes dormir tranquila.
- **Primera atención del día:** suma a tu **racha** de días.
- **Caminar** lo hace feliz y le da vínculo. Con 3.000, 6.000 y 10.000 pasos en el día sube de nivel.

Un Pokémon bien cuidado evoluciona antes y trae mejores huevos (más raros y más shinies).

### Panel 7 · Jugar, entrenar y gastar

**Juegos** tiene seis minijuegos, dos por estadística:

| Estadística | Juegos |
|---|---|
| **ATK** | Saco boxeo, Secuencia Combos |
| **DEF** | Concentración cascada, Bloqueo de ataques |
| **SPD** | Perseguir pelota, Carro (inclina la placa) |

También en Juegos: **Combate** (8 gimnasios con insignias) y **Viaje** (manda a un Pokémon de la Caja de viaje).

Ganas **monedas** jugando, caminando, en gimnasios y viajes. Gástalas en la **Tienda**: objetos, **Zonas** (nuevos
mapas para el patio) y **Casa** (camas, entrenamiento, juguete y más espacio en la Caja).

### Panel 8 · Contraportada: consejos

- La partida se guarda sola. Apagar no hace daño.
- Lleva la placa encima: los pasos son la llave de casi todo.
- Si el Pokémon tiene hambre, la **Baya** gratis siempre está.
- Un Pokémon salvaje puede aparecer en el patio (un arbusto, una roca o arena que se mueve). Tócalo, véncelo y
  captúralo con una **Poké Ball**.
- Guarda un **Revivir**: salva a un Pokémon muy descuidado.
- ¡Agita la placa o inclínala, y mira qué pasa!
- Antes de dormir, deja la placa boca abajo: tu Pokémon se va a la cama y la pantalla se apaga.

*En el librito tienes todos los detalles.*

---

## Parte B · Librito A6 (12 páginas)

### Pág. 1 · Portada

**TamaPoke**
*Manual de entrenadora*

Contenido:

1. La vida de tu Pokémon
2. Comida y Mochila
3. Huevos y evolución
4. La Caja, la casa y los viajes
5. Minijuegos y entrenamiento
6. Gimnasios
7. Pokémon salvajes
8. Pasos, monedas y Tienda
9. Despedidas
10. Tu página: medallas y más
11. Secretos (¡spoilers!)

### Pág. 2 · La vida de tu Pokémon

Tu Pokémon vive en tiempo real: un minuto de verdad es un minuto de juego, también con la placa apagada (hasta 2
semanas).

**Las barras.** **COM**, **FEL** y **ENE** van de 0 a 100. Despierto, la comida baja 1 por minuto; felicidad y
energía, 1 cada 2 minutos. Con hambre se pone triste más deprisa. Las cacas que llevan más de 5 minutos en el suelo
le quitan felicidad: tócalas para limpiarlas.

**Descuidos.** Si una barra llega a 10 o menos, cuenta como descuido: retrasa su evolución un nivel y enfría el
vínculo.

**Dormir.** Dormido recupera energía rápido y gasta mucho menos. Por la noche (22:00-9:00) casi nada.

**Vínculo y racha.** El vínculo es de cada Pokémon y crece con los cuidados (como mucho +10 al día, más +4 por la
primera atención del día). La racha es tuya: un día seguido tras otro. Los dos mejoran tus próximos huevos.

**Niveles.** Sube de nivel con el tiempo: los primeros niveles tardan 20 minutos y los altos, hasta 2 horas.
Caminar y el Caramelo raro lo aceleran.

### Pág. 3 · Comida y Mochila

| Comida | Efecto |
|---|---|
| **Baya** (gratis) | +20 COM |
| Baya de color | +30 COM, +3 FEL |
| Baya favorita | +35 COM, +12 FEL, ♥ y vínculo |
| **Baya dorada** | +50 COM, +15 FEL |
| **Tarta** | COM llena durante 3 horas, +12 FEL, pero engorda |

La comida que eliges aparece delante del Pokémon y se la come en cuanto termina lo que tenga. Cuando descubres su baya
favorita, queda marcada con una estrella.

**La Mochila** (botón del medio) guarda tus objetos. Toca uno para usarlo. Con dos Pokémon, te pregunta para quién.

- **Proteína / Hierro / Carburante:** +3 de ATK / DEF / SPD.
- **Caramelo raro:** +1 nivel.
- **Bebida energética:** ENE a 100; durante 1 hora no se cansa y durante 2 horas más se cansa más lento.
- **Amuleto Iris:** el próximo huevo tiene más posibilidades de ser shiny.
- **Revivir, Poké Ball, Cebo:** ver páginas 9 y 7.

### Pág. 4 · Huevos y evolución

**Huevos.** Caminar trae uno cada 8.000-15.000 pasos (unos 3 a la semana caminando 5.000 pasos al día). Van a la
Mochila (caben 30). Con una casa libre, toca **Abrir un huevo** y elige cuál. Un huevo en el patio nace a las 2
horas; agitar la placa lo acelera un poco.

En el selector, los huevos conocidos salen con nombre y los colores de su tipo (los de captura nacen en 30 minutos).
Los demás son **Huevos misteriosos**: su especie se decide al llegar a casa, y suele ser una que aún no tienes
registrada.

**Evolución.** Nunca pasa sola. Cuando tiene el nivel y **todas las barras a 40 o más**, aparece un "!" y la opción
**Evolución** en su menú. Puedes elegir **Mantener forma** y te lo vuelve a ofrecer al siguiente nivel.

Algunos Pokémon pueden evolucionar en varias formas (Eevee, Gloom, Poliwhirl, Slowpoke, Tyrogue, Wurmple, Clamperl):
eliges cuál, y las que aún no tienes llevan la marca **NUEVO**.

### Pág. 5 · La Caja, la casa y los viajes

**La Caja** (desliza a la derecha) guarda Pokémon que **hibernan**: no comen, no envejecen y no se descuidan. Tienes 4
huecos y puedes comprar hasta 12 en la Tienda (**Casa → Espacio Caja**). Toca un hueco vacío para guardar un Pokémon o
un huevo, y toca uno ocupado para despertarlo. Los Pokémon de la Caja también pueden pelear en los gimnasios.

**Dos en casa.** Caben dos Pokémon en el patio. Juntos juegan, se animan y a veces discuten. Mira el patio de vez en
cuando.

**Mejoras de casa** (Tienda, página **Casa**):

- **Camas:** recuperan más energía al dormir.
- **Entrenamiento:** entrenan solos, o tócalo para una sesión de 1-3 horas que sube ATK, DEF y SPD.
- **Juguete:** juegan solos, o tócalo para +10-20 de felicidad.

**Viajes** (Juegos → **Viaje**): manda un Pokémon de la Caja a una de tus Zonas durante 1, 3 o 6 horas. Vuelve con
monedas (100 / 250 / 500), crecimiento, objetos, recuerdos para tu **Colección** y, a veces, un huevo de viaje.

### Pág. 6 · Minijuegos y entrenamiento

Cada partida entrena una estadística (hasta +18 por partida), da monedas y cansa un poco. Para salir de un juego,
pulsa BOOT.

- **Saco boxeo (ATK):** toca cuando el saco pasa por la zona iluminada. En el dorado, **¡PERFECTO!**
- **Secuencia Combos (ATK):** mira la secuencia de golpes y repítela. Cada ronda añade uno.
- **Concentración cascada (DEF):** mantén pulsado para subir la barra y suelta para bajarla. Quédate en la franja
  verde 45 segundos.
- **Bloqueo de ataques (DEF):** toca el lado por donde viene el ataque, justo antes de que llegue.
- **Perseguir pelota (SPD):** toca la bola. Cada vez va más rápida.
- **Carro (SPD):** inclina la placa para esquivar obstáculos. Tres golpes y se acaba.

Con los dos Pokémon despiertos, te pregunta **¿Quién juega?**

ATK, DEF y SPD, junto con el nivel y la especie, deciden los combates. Mira la página **Estadísticas** de su ficha.

### Pág. 7 · Gimnasios

Juegos → **Combate** → **Gimnasio**. Hay 8 gimnasios en orden. Cada uno tiene dos rivales y un **JEFE**.

1. Elige tu equipo de 1 a 4 Pokémon (de casa y de la Caja).
2. El combate es automático. Los tipos cuentan como en los juegos de Pokémon.
3. **Tu parte:** toca la pantalla. 5 toques cargan un ataque **¡Especial!**
4. La vida no se recupera entre rivales: si cae uno de los tuyos, entra el siguiente.

**Premios.** La primera victoria da una **insignia** y 50 monedas. Vencer al jefe da a todo el equipo +1 hora de
crecimiento, vínculo y un regalo, una vez al día por gimnasio (un punto ámbar indica que el premio está disponible).

Con las 8 insignias se abren los **Gimnasios expertos**: rivales de nivel 80-100, dos tipos por gimnasio y mejores
premios. Lleva un equipo variado.

### Pág. 8 · Pokémon salvajes

Unas cuantas veces al día (sobre todo al caminar), aparece algo en el patio: un arbusto, una roca o un montón de
arena que se sacude. Se queda 6 horas.

1. Tócalo: **¡Un … salvaje!**
2. Elige un luchador y combate con las reglas del gimnasio.
3. Si ganas: crecimiento, a veces un objeto, y la pregunta **¿Lanzar una Poké Ball?** La captura siempre sale bien:
   te llevas un **huevo** de su familia que nace en 30 minutos (shiny si lo era).
4. Si pierdes, huye.

**La Zona importa.** Los salvajes suelen ser del tipo del mapa de tu patio (Playa: Agua; Volcán: Fuego…). Cambia de
Zona para buscar otros tipos.

**Cebo** (Mochila): hace salir un salvaje al momento, del tipo de tu Zona.

Empiezas con 3 Poké Balls. Hay más en la Tienda (100 monedas), en los gimnasios y en los viajes.

### Pág. 9 · Pasos, monedas y Tienda

**Pasos.** Cuenta siempre que la placa esté encendida, también con la pantalla apagada. Agitarla no cuenta.

| Al caminar | Premio |
|---|---|
| Cada 20 pasos | 1 moneda (hasta 10.000 pasos al día) |
| Cada ~1.000 pasos | un regalo envuelto (hasta 5 al día) |
| 3.000 / 6.000 / 10.000 en el día | +1 / +1 / +2 niveles y 10 / 20 / 40 monedas |
| 8.000-15.000 | un huevo nuevo |

Mira tus pasos de hoy en tu página (desliza arriba → **Paseo**).

**Otras monedas:** minijuegos (3-8, hasta 150 al día), gimnasios, viajes y medallas.

**Tienda:**

| Objeto | Precio |
|---|---|
| Baya dorada | 30 |
| 5 bayas de color | 25 |
| 3 bebidas energéticas | 50 |
| Tarta | 40 |
| Proteína, Hierro, Carburante | 60 |
| Revivir | 80 |
| Poké Ball | 100 |
| Caramelo raro | 150 |
| Zonas (mapas) | 150-800 |
| Mejoras de Casa | 500-1.800 |

### Pág. 10 · Despedidas

Nada termina sin que tú lo decidas.

**Despedida feliz.** Cuando un Pokémon en su forma final ha vivido 3 días, puedes despedirte de él: ve a la última
página de su ficha y mantén pulsado **Liberar**. Se marcha contento, te deja un huevo y 2 Cebos, y tu siguiente
huevo tendrá más suerte (más raros y más shinies).

**Liberar.** Igual, en cualquier momento. Es un final neutro.

**Descuido grave.** Si las tres barras llegan a 0, verás "Se siente abandonado…". Al cabo de una hora sin atención,
se muere. Entonces aparece **Usar un Revivir?** y tienes **1 hora** para decir que sí. Empiezas con 3 Revivir.
Si no, se va bajo la lluvia, y el siguiente huevo será común.

Dormido o con la placa apagada, esto nunca pasa.

Después de un final, la casa queda vacía hasta que abras otro huevo o despiertes a alguien de la Caja.

### Pág. 11 · Tu página: medallas y más

Desliza hacia arriba en el patio. Pasa de página deslizando a izquierda y derecha:

1. **Medallas:** 21 medallas con bronce, plata y oro (25 / 75 / 200 monedas). Toca una para ver qué cuenta.
2. **Paseo:** pasos de hoy, metas y hallazgos.
3. **Insignias:** las de los gimnasios normales y expertos.
4. **Colección:** 45 recuerdos de viaje, 5 por Zona.
5. **Desbloqueos:** grupos especiales de Pokémon que aún no aparecen (ver Secretos).

**Ajustes** (desliza hacia abajo): hora, idioma, volumen (4 niveles) y brillo.

**Pokédex** (desliza a la izquierda): cada especie que crías queda registrada, la normal y la shiny por separado.
¿Llegarás a las 386?

### Pág. 12 · Secretos (¡spoilers!)

*Si te gusta descubrir las cosas tú misma, no sigas leyendo.*

- **¡Agita la placa o inclínala!** Mira qué efecto tiene en tus Pokémon.
- **Fragmentos Fósiles:** búscalos en tus viajes. Si juntas varios, algo bueno pasará…
- **Gimnasios:** al vencerlos se desbloquean nuevos Pokémon para capturar.
- **Legendarios:** avanza en tu colección de recuerdos y en los gimnasios… y mira qué pasa.
- **Nincada:** cuando evoluciona a Ninjask, deja algo más en la Mochila…
- **Shinies:** una buena racha, mucho vínculo y las despedidas felices los hacen más probables.
