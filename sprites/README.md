# Sprites

Every sprite and scene in the clock was **drawn completely by hand in Aseprite**.

The animated GIFs of all 7 scenes are in this folder (exported from Aseprite, shown here at 3x).

<!-- TODO: add the .aseprite files here -->
<table>
<tr>
<td align="center"><img src="gf_night.gif" width="160" alt="Night scene"><br><b>Night</b><br><sub>23:00-06:00</sub></td>
<td align="center"><img src="gf_morning.gif" width="160" alt="Morning scene"><br><b>Morning</b><br><sub>06:00-09:00</sub></td>
<td align="center"><img src="gf_study.gif" width="160" alt="Study scene"><br><b>Study</b><br><sub>Weekdays 09:00-18:00</sub></td>
<td align="center"><img src="gf_evening.gif" width="160" alt="Evening scene"><br><b>Evening</b><br><sub>18:00-23:00</sub></td>
</tr>
<tr>
<td align="center"><img src="gf_rain.gif" width="160" alt="Rain scene"><br><b>Rain</b><br><sub>When raining, while awake</sub></td>
<td align="center"><img src="gf_weekend_park.gif" width="160" alt="Weekend park scene"><br><b>Weekend park</b><br><sub>Sat/Sun 09:00-13:00</sub></td>
<td align="center"><img src="gf_weekend_game.gif" width="160" alt="Weekend game scene"><br><b>Weekend game</b><br><sub>Sat/Sun 13:00-18:00</sub></td>
</tr>
</table>

## How the art gets into the clock

1. Each scene is a looping animation of **64 x 64 pixel** frames, with a limited palette (36 colours across all scenes).
2. The frames were converted into the RLE data in [`../clock_code/her_scenes.h`](../clock_code/her_scenes.h) by a generator script that is **not part of this repo**. That header is generated output, so don't hand-edit it.
3. At run time the firmware draws each frame at 2x scale (128 x 128 on screen).

## The 7 scenes

| Scene (`HerSceneId`) | Frames | Frame time | When |
|---|---|---|---|
| `HER_NIGHT` | 30 | 150 ms | 23:00-06:00 |
| `HER_MORNING` | 16 | 160 ms | 06:00-09:00 |
| `HER_STUDY` | 12 | 160 ms | Weekdays 09:00-18:00 |
| `HER_EVENING` | 16 | 150 ms | 18:00-23:00 |
| `HER_RAIN` | 16 | 110 ms | Raining, while awake |
| `HER_WEEKEND_PARK` | 16 | 160 ms | Sat/Sun 09:00-13:00 |
| `HER_WEEKEND_GAME` | 16 | 140 ms | Sat/Sun 13:00-18:00 |
