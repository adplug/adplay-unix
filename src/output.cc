/*
 * AdPlay/UNIX - OPL2 audio player
 * Copyright (C) 2001 - 2003 Simon Peter <dn.tlp@gmx.net>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.  
 */

#include <stdio.h>
#include <adplug/emuopl.h>
#include <adplug/kemuopl.h>

#include "output.h"
#include "defines.h"

/***** Player *****/

Player::Player()
  : p(0), playing(false)
{
}

Player::~Player()
{
  if(p) delete p;
}

/***** EmuPlayer *****/

long EmuPlayer::minicnt = 0;

EmuPlayer::EmuPlayer(Copl *nopl, unsigned char nbits, unsigned char nchannels,
		     unsigned long nfreq, unsigned long nbufsize)
  : opl(nopl), buf_size(nbufsize), freq(nfreq), bits(nbits), channels(nchannels), volume(100)
{
  audiobuf = new char [buf_size * getsampsize()];
}

EmuPlayer::~EmuPlayer()
{
  delete [] audiobuf;
}

// Some output plugins (ALSA) need to change the buffer size mid-init
void EmuPlayer::setbufsize(unsigned long nbufsize)
{
  delete [] audiobuf;
  buf_size = nbufsize;
  audiobuf = new char [buf_size * getsampsize()];
}

void EmuPlayer::frame()
{
  long i, towrite = buf_size;
  char *pos = audiobuf;

  // Prepare audiobuf with emulator output
  while(towrite > 0) {
    while(minicnt < 0) {
      minicnt += freq;
      playing = p->update();
    }
    i = MIN(towrite, (long)(minicnt / p->getrefresh() + 4) & ~3);
    opl->update((short *)pos, i);
    pos += i * getsampsize(); towrite -= i;
    i = (long)(p->getrefresh() * i);
    minicnt -= MAX(1, i);
  }

  // Apply software volume after synthesis; changes take effect next buffer.
  if (volume != 100) {
    unsigned long samples = buf_size * channels;
    if (bits == 16) {
      short *sample = (short *)audiobuf;
      for (unsigned long n = 0; n < samples; ++n)
        sample[n] = (short)((int)sample[n] * (int)volume / 100);
    } else {
      signed char *sample = (signed char *)audiobuf;
      for (unsigned long n = 0; n < samples; ++n)
        sample[n] = (signed char)((int)sample[n] * (int)volume / 100);
    }
  }

  // call output driver
  output(audiobuf, buf_size * getsampsize());
}

void EmuPlayer::reset()
{
  minicnt = 0;
}

void EmuPlayer::set_volume(unsigned int percent)
{
  volume = percent > 500 ? 500 : percent;
}
