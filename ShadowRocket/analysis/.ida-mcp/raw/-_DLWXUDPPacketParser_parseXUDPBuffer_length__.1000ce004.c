// -[DLWXUDPPacketParser parseXUDPBuffer:length:] @ 0x1000ce004
bool __cdecl -[DLWXUDPPacketParser parseXUDPBuffer:length:](
        DLWXUDPPacketParser *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  unsigned __int64 status; // x8
  bool v5; // w19
  char *v6; // x20
  unsigned __int8 *v8; // x23
  unsigned __int64 v9; // kr00_8
  __int64 chunkLocation; // x10
  size_t v11; // x22
  NSData *v12; // x22
  unsigned __int16 v13; // w9
  unsigned __int16 v14; // w8
  __int64 chunkLength; // x9
  void *v16; // x0
  unsigned __int16 v17; // w8
  unsigned int v18; // w9
  int v19; // w8

  v5 = 1;
  if ( (__int64)a4 >= 1 )
  {
    v6 = (char *)a3;
    v8 = (unsigned __int8 *)a3 + a4;
    while ( 2 )
    {
      v9 = status;
      status = (unsigned __int8)*v6;
      switch ( self->state )
      {
        case 0u:
          status = (unsigned int)((_DWORD)status << 8);
          self->metaLength = status;
          self->state = 1;
          goto LABEL_46;
        case 1u:
          v17 = self->metaLength | status;
          v18 = v17;
          self->metaLength = v17;
          status = 2;
          self->state = 2;
          if ( v18 > 0x200 )
            return 0;
          goto LABEL_46;
        case 2u:
          status = 3;
          goto LABEL_45;
        case 3u:
          status = 4;
          goto LABEL_45;
        case 4u:
          self->status = status;
          self->state = 5;
          status = (unsigned __int8)(status - 5);
          if ( (unsigned int)status < 0xFC )
            return 0;
          goto LABEL_46;
        case 5u:
          self->option = status;
          v19 = ((int)((_DWORD)status << 31) >> 31) & 6;
          if ( self->metaLength > 4u )
            LOBYTE(v19) = 8;
          self->state = v19;
          status = self->status;
          if ( (_DWORD)status == 3 )
            goto LABEL_48;
          goto LABEL_46;
        case 6u:
          status = (unsigned int)((_DWORD)status << 8);
          self->chunkLength = status;
          self->state = 7;
          goto LABEL_46;
        case 7u:
          chunkLength = self->chunkLength;
          self->chunkLength = chunkLength | status;
          if ( (unsigned int)chunkLength | (unsigned int)status )
          {
            v16 = malloc(chunkLength | status);
            self->payload = v16;
            if ( !v16 )
              return 0;
            status = 14;
          }
          else
          {
            status = 0;
          }
LABEL_45:
          self->state = status;
LABEL_46:
          ++v6;
LABEL_47:
          if ( v6 < (char *)v8 )
            continue;
LABEL_48:
          v5 = 1;
          break;
        case 8u:
          if ( self->status == 1 || (_DWORD)status == 2 )
          {
            self->network = status;
            status = 12;
          }
          else
          {
            self->chunkLength = (_WORD)status << 8;
            status = 7;
          }
          goto LABEL_45;
        case 9u:
          self->addressType = status;
          switch ( (_DWORD)status )
          {
            case 1:
              v14 = 4;
              break;
            case 2:
              status = 10;
              goto LABEL_45;
            case 3:
              v14 = 16;
              break;
            default:
              return 0;
          }
          self->addressLength = v14;
          status = 11;
          goto LABEL_45;
        case 0xAu:
          self->addressLength = status;
          self->state = 11;
          goto LABEL_46;
        case 0xBu:
          status = self->addressLength;
          if ( v8 - (unsigned __int8 *)v6 >= status )
          {
            v13 = 0;
            self->state = 6;
          }
          else
          {
            v13 = status - ((_WORD)v8 - (_WORD)v6);
            status = v8 - (unsigned __int8 *)v6;
          }
          self->addressLength = v13;
          v6 += status;
          goto LABEL_47;
        case 0xCu:
          self->state = 13;
          goto LABEL_46;
        case 0xDu:
          self->state = 9;
          goto LABEL_46;
        case 0xEu:
          chunkLocation = self->chunkLocation;
          if ( (unsigned __int64)self->chunkLength - chunkLocation >= v8 - (unsigned __int8 *)v6 )
            v11 = v8 - (unsigned __int8 *)v6;
          else
            v11 = self->chunkLength - chunkLocation;
          memcpy((char *)self->payload + chunkLocation, v6, v11);
          v6 += v11;
          status = self->chunkLocation + (unsigned int)v11;
          self->chunkLocation += v11;
          if ( self->chunkLength == (unsigned __int16)status )
          {
            v12 = objc_retainAutoreleasedReturnValue(
                    +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                      &OBJC_CLASS___NSData,
                      "dataWithBytesNoCopy:length:freeWhenDone:",
                      self->payload,
                      (unsigned __int16)status,
                      1));
            -[NSMutableArray addObject:](self->packets, "addObject:", v12);
            self->state = 0;
            self->payload = 0;
            self->chunkLocation = 0;
            self->chunkLength = 0;
            objc_release(v12);
          }
          goto LABEL_47;
        default:
          status = v9;
          goto LABEL_47;
      }
      break;
    }
  }
  return v5;
}
