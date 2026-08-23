// ============================================================================
//  fondo_st7796s.h - Escena estatica tipo Breakout arcade para el TFT 4.0"
//  480x320 (ST7796S). Es solo decorativa (bring-up del panel): filas de
//  ladrillos de colores, paleta y pelota, centradas en el panel. No conoce
//  juego.h ni las reglas reales del Breakout.
// ============================================================================
#ifndef FONDO_ST7796S_H
#define FONDO_ST7796S_H

// Recorre el panel entero por bandas (lienzo_st7796s_iniciar_banda /
// lienzo_st7796s_enviar_banda) dibujando la escena completa. pantalla_st7796s_iniciar()
// debe haberse llamado antes.
void fondo_st7796s_dibujar(void);

#endif // FONDO_ST7796S_H
