// -[DLWAmneziaWGObfuscator deobfsBuffer:src:length:] @ 0x100152f7c
signed __int64 __cdecl -[DLWAmneziaWGObfuscator deobfsBuffer:src:length:](
        DLWAmneziaWGObfuscator *self,
        SEL a2,
        char *a3,
        const char *a4,
        unsigned __int64 a5)
{
  __int64 v5; // x10
  const char *v6; // x8
  unsigned int v7; // w11
  __int64 v8; // x9
  const char *v9; // x10
  unsigned int v10; // w11
  __int64 v11; // x9
  const char *v12; // x10
  unsigned int v13; // w11
  __int64 v14; // x8
  unsigned int v15; // w9
  signed __int64 v16; // x19
  __int128 v17; // q1
  __int128 v18; // q0
  __int128 v19; // q1
  __int128 v20; // q3
  __int128 v21; // q0
  __int128 v22; // q1
  __int128 v23; // q2
  __int128 v24; // q1
  __int128 v25; // q0
  __int128 v26; // q1
  __int128 v27; // q2
  __int128 v28; // q0
  __int128 v29; // q1
  __int128 v30; // q3

  if ( self->headerProtectionEnabled )
    return -[DLWAmneziaWGObfuscator deobfsHeaderProtectedBuffer:src:length:](
             self,
             "deobfsHeaderProtectedBuffer:src:length:",
             a3,
             a4,
             a5);
  v5 = self->msgTypeToJunkSize[0];
  if ( v5 + 148 == a5 || v5 + 148 < a5 && self->v3Config.random_trailers )
  {
    v6 = &a4[v5];
    v7 = *(_DWORD *)&a4[v5];
    if ( v7 >= self->magicHeaders[0].min && v7 <= self->magicHeaders[0].max )
    {
      if ( self->msgTypeToJunkSize[0] || v5 + 148 < a5 )
      {
        v17 = *((_OWORD *)v6 + 1);
        *(_OWORD *)a3 = *(_OWORD *)v6;
        *((_OWORD *)a3 + 1) = v17;
        v18 = *((_OWORD *)v6 + 2);
        v19 = *((_OWORD *)v6 + 3);
        v20 = *((_OWORD *)v6 + 5);
        *((_OWORD *)a3 + 4) = *((_OWORD *)v6 + 4);
        *((_OWORD *)a3 + 5) = v20;
        *((_OWORD *)a3 + 2) = v18;
        *((_OWORD *)a3 + 3) = v19;
        v21 = *((_OWORD *)v6 + 6);
        v22 = *((_OWORD *)v6 + 7);
        v23 = *((_OWORD *)v6 + 8);
        *((_DWORD *)a3 + 36) = *((_DWORD *)v6 + 36);
        *((_OWORD *)a3 + 7) = v22;
        *((_OWORD *)a3 + 8) = v23;
        *((_OWORD *)a3 + 6) = v21;
        return 148;
      }
      return 0;
    }
  }
  v8 = self->msgTypeToJunkSize[1];
  if ( v8 + 92 == a5 || v8 + 92 < a5 && self->v3Config.random_trailers )
  {
    v9 = &a4[v8];
    v10 = *(_DWORD *)&a4[v8];
    if ( v10 >= self->magicHeaders[1].min && v10 <= self->magicHeaders[1].max )
    {
      if ( self->msgTypeToJunkSize[1] || v8 + 92 < a5 )
      {
        v24 = *((_OWORD *)v9 + 1);
        *(_OWORD *)a3 = *(_OWORD *)v9;
        *((_OWORD *)a3 + 1) = v24;
        v25 = *((_OWORD *)v9 + 2);
        v26 = *((_OWORD *)v9 + 3);
        v27 = *((_OWORD *)v9 + 4);
        *(_OWORD *)(a3 + 76) = *(_OWORD *)(v9 + 76);
        *((_OWORD *)a3 + 3) = v26;
        *((_OWORD *)a3 + 4) = v27;
        *((_OWORD *)a3 + 2) = v25;
        return 92;
      }
      return 0;
    }
  }
  v11 = self->msgTypeToJunkSize[2];
  if ( v11 + 64 == a5 || v11 + 64 < a5 && self->v3Config.random_trailers )
  {
    v12 = &a4[v11];
    v13 = *(_DWORD *)&a4[v11];
    if ( v13 >= self->magicHeaders[2].min && v13 <= self->magicHeaders[2].max )
    {
      if ( self->msgTypeToJunkSize[2] || v11 + 64 < a5 )
      {
        v28 = *(_OWORD *)v12;
        v29 = *((_OWORD *)v12 + 1);
        v30 = *((_OWORD *)v12 + 3);
        *((_OWORD *)a3 + 2) = *((_OWORD *)v12 + 2);
        *((_OWORD *)a3 + 3) = v30;
        *(_OWORD *)a3 = v28;
        *((_OWORD *)a3 + 1) = v29;
        return 64;
      }
      return 0;
    }
  }
  v14 = self->msgTypeToJunkSize[3];
  if ( v14 + 32 <= a5 )
  {
    v15 = *(_DWORD *)&a4[v14];
    if ( v15 >= self->magicHeaders[3].min && v15 <= self->magicHeaders[3].max )
    {
      if ( self->msgTypeToJunkSize[3] )
      {
        v16 = a5 - v14;
        memcpy(a3, &a4[v14], a5 - v14);
        return v16;
      }
      return 0;
    }
  }
  return -1;
}
