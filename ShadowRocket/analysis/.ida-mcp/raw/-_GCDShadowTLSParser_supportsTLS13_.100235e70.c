// -[GCDShadowTLSParser supportsTLS13] @ 0x100235e70
unsigned __int8 __cdecl -[GCDShadowTLSParser supportsTLS13](GCDShadowTLSParser *self, SEL a2)
{
  char *v3; // x19
  unsigned __int64 v4; // x0
  __int64 v5; // x9
  char *v6; // x19
  unsigned int v7; // t1
  unsigned __int64 v8; // x8
  char *v9; // x11
  unsigned int v10; // w10
  int v11; // w9
  unsigned int v12; // w10
  _WORD *v13; // x12
  unsigned __int64 v14; // x8
  unsigned int v15; // w14
  __int64 v16; // x13
  unsigned __int16 *v17; // x15

  v3 = -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer");
  v4 = -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes");
  if ( v4 >= 0x2A )
  {
    v7 = (unsigned __int8)v3[38];
    v6 = v3 + 38;
    v5 = v7;
    v8 = v7 + 44LL;
    if ( v4 >= v8 )
    {
      v9 = &v6[v5];
      v10 = *(unsigned __int16 *)&v6[v5 + 4];
      if ( *(_WORD *)&v6[v5 + 4] )
      {
        v11 = 0;
        v12 = __rev16(v10);
        v13 = v9 + 6;
        do
        {
          v14 = v8 + 4;
          if ( v4 < v14 )
            break;
          v15 = (unsigned __int16)v13[1];
          v16 = __rev16(v15);
          v8 = v14 + v16;
          if ( v4 < v8 )
            break;
          v17 = v13 + 2;
          if ( *v13 == 11008 )
          {
            if ( v15 != 512 )
              return 0;
            return *v17 == 1027;
          }
          v13 = (unsigned __int16 *)((char *)v17 + v16);
          ++v11;
        }
        while ( v12 > (unsigned __int16)v11 );
      }
    }
  }
  return 0;
}
