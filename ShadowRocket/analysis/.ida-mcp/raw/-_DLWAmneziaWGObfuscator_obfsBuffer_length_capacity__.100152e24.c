// -[DLWAmneziaWGObfuscator obfsBuffer:length:capacity:] @ 0x100152e24
signed __int64 __cdecl -[DLWAmneziaWGObfuscator obfsBuffer:length:capacity:](
        DLWAmneziaWGObfuscator *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4,
        unsigned __int64 a5)
{
  unsigned __int64 v5; // x19
  unsigned __int64 v8; // x26
  signed __int64 v11; // x0
  signed __int64 v12; // x24
  char *v13; // x8
  size_t v14; // x25
  unsigned __int64 v15; // x2
  __int64 v16; // x3
  unsigned int v17; // w0
  unsigned __int64 v18; // x22
  unsigned __int64 v19; // x21

  v5 = -1;
  if ( a4 >= 4 )
  {
    v8 = a5 - a4;
    if ( a5 >= a4 )
    {
      v11 = -[DLWAmneziaWGObfuscator messageIndexWithMessageType:](
              self,
              "messageIndexWithMessageType:",
              *(unsigned int *)a3);
      if ( v11 < 0 )
      {
        if ( self->headerProtectionEnabled )
          return -1;
        else
          return a4;
      }
      else
      {
        v12 = v11;
        v13 = (char *)self + 2 * v11;
        v14 = *((unsigned __int16 *)v13 + 28);
        v5 = a4;
        if ( *((_WORD *)v13 + 28) )
        {
          if ( v8 < v14 )
            return -1;
          memmove(&a3[v14], a3, a4);
          arc4random_buf(a3, v14);
          v5 = v14 + a4;
        }
        if ( v12 == 3 )
          -[DLWAmneziaWGObfuscator updateUDPWindowWithPacketSize:](self, "updateUDPWindowWithPacketSize:", v5);
        if ( self->headerProtectionEnabled )
        {
          if ( v12 == 3 )
            v15 = 16;
          else
            v15 = a4;
          if ( v15 > a4 )
            return -1;
          sub_1000040C4(&a3[v14], &a3[v14]);
        }
        if ( v12 != 3 && self->v3Config.random_trailers )
        {
          v16 = v12 == 2 ? 500LL : self->udpWindow;
          v17 = -[DLWAmneziaWGObfuscator randomTrailerSizeForPacketSize:udpWindow:](
                  self,
                  "randomTrailerSizeForPacketSize:udpWindow:",
                  v5,
                  v16);
          v18 = v17;
          v19 = a5 - v5;
          if ( v17 && v19 >= v17 )
          {
            arc4random_buf(&a3[v5], v17);
            v5 += v18;
          }
          if ( v19 < v18 )
            return -1;
        }
      }
    }
  }
  return v5;
}
