/*
** Nofrendo (c) 1998-2000 Matthew Conte (matt@conte.com)
**
**
** This program is free software; you can redistribute it and/or
** modify it under the terms of version 2 of the GNU Library General 
** Public License as published by the Free Software Foundation.
**
** This program is distributed in the hope that it will be useful, 
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU 
** Library General Public License for more details.  To obtain a 
** copy of the GNU Library General Public License, write to the Free 
** Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
**
** Any permitted reproduction of these routines, in whole or in part,
** must bear this legend.
**
**
** nes_pal.h
**
** NES palette definition
** $Id: nes_pal.h,v 1.1.1.1 2001/04/27 07:03:54 neil Exp $
*/
/* t-NES: legend restored from espressif/esp32-nesemu; this file was changed by DSN and t-NES */
#ifndef _NESPAL_H_
#define _NESPAL_H_

extern rgb_t nes_palette[];
extern rgb_t shady_palette[];

extern void pal_generate(void); 
extern void pal_dechue(void);
extern void pal_inchue(void);
extern void pal_dectint(void);
extern void pal_inctint(void);

#endif
