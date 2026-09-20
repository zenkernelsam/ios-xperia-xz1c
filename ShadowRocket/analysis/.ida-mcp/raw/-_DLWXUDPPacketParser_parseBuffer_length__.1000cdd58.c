// -[DLWXUDPPacketParser parseBuffer:length:] @ 0x1000cdd58
bool __cdecl -[DLWXUDPPacketParser parseBuffer:length:](
        DLWXUDPPacketParser *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  id WeakRetained; // x21
  unsigned int v8; // w23
  bool v9; // w21
  char *v10; // x24
  int state; // w8
  int v12; // w9
  int v13; // w8
  id v14; // x22
  unsigned __int8 v15; // w23
  int v16; // w22
  _WORD *v17; // x0
  __int64 chunkLocation; // x10
  size_t v19; // x22
  unsigned __int16 v20; // w8
  id v21; // x22
  unsigned __int8 v22; // w23
  _QWORD *v23; // x0
  __int64 v24; // x22
  _QWORD *v25; // x22
  id v26; // x22
  unsigned int v27; // w23
  void *payload; // x2
  __int64 chunkLength; // x3
  NSData *v30; // x22
  _QWORD v32[5]; // [xsp+8h] [xbp-78h] BYREF

  WeakRetained = objc_loadWeakRetained((id *)&self->_backend);
  v8 = (unsigned int)objc_msgSend(WeakRetained, "flags");
  objc_release(WeakRetained);
  if ( (v8 & 0x100000) != 0 )
    return -[DLWXUDPPacketParser parseXUDPBuffer:length:](self, "parseXUDPBuffer:length:", a3, a4);
  v9 = 1;
  if ( (__int64)a4 < 1 )
    return v9;
  v10 = (char *)a3 + a4;
  while ( 1 )
  {
    state = self->state;
    if ( state == 14 )
    {
      chunkLocation = self->chunkLocation;
      if ( (unsigned __int64)self->chunkLength - chunkLocation >= v10 - (_BYTE *)a3 )
        v19 = v10 - (_BYTE *)a3;
      else
        v19 = self->chunkLength - chunkLocation;
      memcpy((char *)self->payload + chunkLocation, a3, v19);
      a3 = (char *)a3 + v19;
      v20 = self->chunkLocation + v19;
      self->chunkLocation = v20;
      if ( self->chunkLength == v20 )
      {
        v21 = objc_loadWeakRetained((id *)&self->_backend);
        v22 = (unsigned __int8)objc_msgSend(v21, "flags");
        objc_release(v21);
        if ( (v22 & 0x40) != 0 )
        {
          payload = self->payload;
          chunkLength = self->chunkLength;
        }
        else
        {
          sub_1000C152C(v32, self->payload, self->chunkLength);
          LODWORD(v32[0]) = 1;
          v23 = objc_loadWeakRetained((id *)&self->_backend);
          v24 = v23[21];
          objc_release(v23);
          if ( v24 )
          {
            v25 = objc_loadWeakRetained((id *)&self->_backend);
            sub_1001D21BC(v25[21], v32);
            objc_release(v25);
          }
          v26 = objc_loadWeakRetained((id *)&self->_backend);
          v27 = (unsigned int)objc_msgSend(v26, "flags");
          objc_release(v26);
          if ( (v27 & 0x80000) != 0 )
            sub_1001D2A44(v32);
          payload = (void *)v32[4];
          chunkLength = v32[2];
        }
        v30 = objc_retainAutoreleasedReturnValue(
                +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                  &OBJC_CLASS___NSData,
                  "dataWithBytesNoCopy:length:freeWhenDone:",
                  payload,
                  chunkLength,
                  1));
        -[NSMutableArray addObject:](self->packets, "addObject:", v30);
        objc_release(v30);
        self->state = 0;
        self->payload = 0;
        self->chunkLocation = 0;
        self->chunkLength = 0;
      }
      goto LABEL_29;
    }
    v12 = *(unsigned __int8 *)a3;
    if ( state == 1 )
      break;
    if ( !self->state )
    {
      self->chunkLength = (_WORD)v12 << 8;
      self->chunkLocation = 0;
      self->state = 1;
LABEL_16:
      a3 = (char *)a3 + 1;
    }
LABEL_29:
    if ( a3 >= v10 )
      return 1;
  }
  v13 = self->chunkLength | v12;
  self->chunkLength |= v12;
  if ( !v13 )
  {
LABEL_15:
    self->state = v13;
    goto LABEL_16;
  }
  v14 = objc_loadWeakRetained((id *)&self->_backend);
  v15 = (unsigned __int8)objc_msgSend(v14, "flags");
  objc_release(v14);
  v16 = self->chunkLength;
  if ( (v15 & 0x40) == 0 )
  {
    self->chunkLocation = 2;
    v16 += 2;
    self->chunkLength = v16;
  }
  v17 = malloc((unsigned __int16)v16);
  self->payload = v17;
  if ( v17 )
  {
    if ( self->chunkLocation == 2 )
      *v17 = bswap32(v16 - 2) >> 16;
    LOBYTE(v13) = 14;
    goto LABEL_15;
  }
  return 0;
}
