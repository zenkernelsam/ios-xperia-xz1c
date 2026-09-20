// -[DLWUoTPacketParser parseWithBytes:length:] @ 0x100111158
bool __cdecl -[DLWUoTPacketParser parseWithBytes:length:](
        DLWUoTPacketParser *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  bool v4; // w19
  char *v5; // x21
  char *v7; // x23
  int v8; // w8
  unsigned int state; // w9
  unsigned __int64 v10; // x22
  unsigned int v11; // w8
  unsigned int chunkLength; // w9
  size_t v13; // x0
  unsigned __int16 v14; // w8
  unsigned int v15; // w9
  unsigned int v16; // w8
  bool v17; // cf
  unsigned int v18; // w8
  __int64 chunkLocation; // x10
  size_t v20; // x22
  unsigned int v21; // w9
  unsigned int v22; // w3
  NSData *v23; // x22
  unsigned __int64 addressLength; // x8
  unsigned __int16 v25; // w9
  void *v26; // x0
  unsigned __int8 v27; // w8

  v4 = 1;
  if ( (__int64)a4 >= 1 )
  {
    v5 = (char *)a3;
    v7 = (char *)a3 + a4;
    while ( 1 )
    {
      v8 = (unsigned __int8)*v5;
      state = self->state;
      if ( state <= 4 )
      {
        if ( self->state <= 1u )
        {
          if ( self->state )
          {
            chunkLength = self->chunkLength;
            v13 = chunkLength | v8;
            self->chunkLength = v13;
            if ( HIWORD(chunkLength) )
              goto LABEL_52;
            self->state = 2;
            self->payload = malloc(v13);
          }
          else
          {
            self->chunkLocation = 0;
            self->chunkLength = v8 << 8;
            self->state = 1;
          }
          goto LABEL_48;
        }
        switch ( state )
        {
          case 2u:
            chunkLocation = self->chunkLocation;
            if ( v7 - v5 >= (unsigned __int64)(unsigned int)(self->chunkLength - chunkLocation) )
              v20 = (unsigned int)(self->chunkLength - chunkLocation);
            else
              v20 = v7 - v5;
            memcpy((char *)self->payload + chunkLocation, v5, v20);
            v5 += v20;
            v21 = self->chunkLength;
            v22 = self->chunkLocation + v20;
            self->chunkLocation = v22;
            if ( v22 == v21 )
            {
              v23 = objc_retainAutoreleasedReturnValue(
                      +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                        &OBJC_CLASS___NSData,
                        "dataWithBytesNoCopy:length:freeWhenDone:",
                        self->payload));
              -[NSMutableArray addObject:](self->packets, "addObject:", v23);
              self->state = self->first;
              self->payload = 0;
              objc_release(v23);
            }
            break;
          case 3u:
            if ( *v5 )
            {
              if ( v8 != 2 )
              {
                if ( v8 == 1 )
                {
                  v14 = 18;
                  goto LABEL_46;
                }
LABEL_48:
                ++v5;
                break;
              }
              v27 = 4;
            }
            else
            {
              v14 = 6;
LABEL_46:
              self->addressLength = v14;
              v27 = 5;
            }
            self->state = v27;
            goto LABEL_48;
          case 4u:
            self->addressLength = v8 + 2;
            self->state = 5;
            goto LABEL_48;
        }
      }
      else if ( self->state > 8u )
      {
        switch ( state )
        {
          case 9u:
            self->chunkLength |= v8 << 8;
            self->state = 10;
            goto LABEL_48;
          case 0xAu:
            v15 = self->chunkLength;
            v16 = v15 | v8;
            self->chunkLength = v16;
            if ( HIWORD(v15) || (v17 = v16 >= 0x24, v18 = v16 - 36, !v17) )
            {
LABEL_52:
              v4 = 0;
              self->state = 6;
              return v4;
            }
            self->chunkLocation = 36;
            self->chunkLength = v18;
            ++v5;
            self->state = 11;
            break;
          case 0xBu:
            v10 = self->chunkLocation;
            if ( v7 - v5 >= v10 )
            {
              self->state = 2;
              v26 = malloc(self->chunkLength);
              v11 = 0;
              self->payload = v26;
            }
            else
            {
              v11 = v10 - ((_DWORD)v7 - (_DWORD)v5);
              v10 = v7 - v5;
            }
            self->chunkLocation = v11;
            v5 += v10;
            break;
        }
      }
      else
      {
        switch ( state )
        {
          case 5u:
            addressLength = self->addressLength;
            if ( v7 - v5 >= addressLength )
            {
              v25 = 0;
              self->state = 0;
            }
            else
            {
              v25 = addressLength - ((_WORD)v7 - (_WORD)v5);
              addressLength = v7 - v5;
            }
            self->addressLength = v25;
            v5 += addressLength;
            break;
          case 7u:
            self->chunkLocation = 0;
            self->chunkLength = v8 << 24;
            self->state = 8;
            goto LABEL_48;
          case 8u:
            self->chunkLength |= v8 << 16;
            self->state = 9;
            goto LABEL_48;
        }
      }
      if ( v5 >= v7 )
        return 1;
    }
  }
  return v4;
}
