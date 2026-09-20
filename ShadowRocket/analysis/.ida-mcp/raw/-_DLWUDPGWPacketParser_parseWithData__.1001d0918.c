// -[DLWUDPGWPacketParser parseWithData:] @ 0x1001d0918
void __cdecl -[DLWUDPGWPacketParser parseWithData:](DLWUDPGWPacketParser *self, SEL a2, id a3)
{
  id v4; // x20
  char *v5; // x21
  char *v6; // x0
  char *v7; // x22
  unsigned int v8; // w8
  unsigned int state; // w9
  __int64 chunkLength; // x8
  __int64 chunkLocation; // x9
  size_t v12; // x23
  unsigned __int16 v13; // w9
  NSData *v14; // x23
  unsigned __int16 v15; // w8
  __int16 v16; // w8
  char v17; // w9
  unsigned __int8 v18; // w8
  unsigned __int64 headerLength; // x8
  __int64 v20; // x9
  int v21; // w8

  v4 = objc_retain(a3);
  v5 = (char *)objc_msgSend(v4, "length");
  v6 = (char *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
  if ( v5 )
  {
    v7 = v6;
    while ( 1 )
    {
      v8 = (unsigned __int8)*v7;
      state = self->state;
      if ( state <= 3 )
      {
        if ( self->state <= 1u )
        {
          if ( self->state )
          {
            if ( self->_type == 2 )
              v15 = self->chunkLength | v8;
            else
              v15 = self->chunkLength | ((_WORD)v8 << 8);
            self->chunkLength = v15;
            self->state = 2;
          }
          else
          {
            if ( self->_type == 2 )
              LOWORD(v8) = (_WORD)v8 << 8;
            self->chunkLength = v8;
            self->state = 1;
          }
          goto LABEL_62;
        }
        if ( state == 2 )
        {
          self->flags = v8;
          self->state = 3;
          if ( self->_type == 2 )
          {
            self->skip = (v8 & 2) == 0;
            LOWORD(v8) = 6;
          }
          else
          {
            self->skip = v8 & 1;
            if ( (v8 & 8) != 0 )
              LOWORD(v8) = 21;
            else
              LOWORD(v8) = 9;
          }
          self->chunkLength -= v8;
          goto LABEL_61;
        }
        if ( state != 3 )
          goto LABEL_45;
        self->connid = v8;
        self->state = 4;
        goto LABEL_60;
      }
      if ( self->state <= 5u )
        break;
      switch ( state )
      {
        case 6u:
          self->state = 7;
          self->chunkLength += ~(_WORD)v8;
          LOBYTE(v8) = v8 + self->headerLength;
LABEL_61:
          self->headerLength = v8 - 1;
LABEL_62:
          --v5;
          ++v7;
          if ( !v5 )
            goto LABEL_63;
          break;
        case 7u:
          headerLength = self->headerLength;
          if ( (unsigned __int64)v5 >= headerLength )
            v20 = self->headerLength;
          else
            v20 = (__int64)v5;
          v5 -= v20;
          v7 += v20;
          v21 = headerLength - v20;
          self->headerLength = v21;
          if ( !v21 )
          {
            self->state = 8;
            if ( !self->skip )
              self->payload = (char *)malloc(self->chunkLength);
          }
          goto LABEL_45;
        case 8u:
          chunkLength = self->chunkLength;
          chunkLocation = self->chunkLocation;
          if ( chunkLength - chunkLocation >= (unsigned __int64)v5 )
            v12 = (size_t)v5;
          else
            v12 = chunkLength - chunkLocation;
          if ( !self->skip )
          {
            memcpy(&self->payload[chunkLocation], v7, v12);
            LOWORD(chunkLocation) = self->chunkLocation;
            LODWORD(chunkLength) = self->chunkLength;
          }
          v5 -= v12;
          v7 += v12;
          v13 = chunkLocation + v12;
          self->chunkLocation = v13;
          if ( (_DWORD)chunkLength == v13 )
          {
            if ( !self->skip )
            {
              v14 = objc_retainAutoreleasedReturnValue(
                      +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                        &OBJC_CLASS___NSData,
                        "dataWithBytesNoCopy:length:freeWhenDone:",
                        self->payload,
                        (unsigned int)chunkLength,
                        1));
              -[NSMutableArray addObject:](self->packets, "addObject:", v14);
              objc_release(v14);
            }
            self->state = 0;
            self->payload = 0;
            *(_DWORD *)&self->chunkLocation = 0;
            if ( !v5 )
              goto LABEL_63;
          }
          else
          {
LABEL_45:
            if ( !v5 )
              goto LABEL_63;
          }
          break;
        default:
          goto LABEL_45;
      }
    }
    if ( state == 4 )
    {
      self->connid |= (_WORD)v8 << 8;
      if ( self->skip )
      {
        v18 = 0;
      }
      else if ( self->_type == 2 )
      {
        v18 = 5;
      }
      else
      {
        v18 = 7;
      }
    }
    else
    {
      if ( state != 5 )
        goto LABEL_45;
      switch ( v8 )
      {
        case 1u:
          v16 = -4;
          v17 = 4;
LABEL_58:
          self->headerLength += v17;
          self->chunkLength += v16;
          v18 = 7;
          break;
        case 3u:
          v18 = 6;
          break;
        case 4u:
          v16 = -16;
          v17 = 16;
          goto LABEL_58;
        default:
LABEL_60:
          LOBYTE(v8) = self->headerLength;
          goto LABEL_61;
      }
    }
    self->state = v18;
    goto LABEL_60;
  }
LABEL_63:
  objc_release(v4);
}
