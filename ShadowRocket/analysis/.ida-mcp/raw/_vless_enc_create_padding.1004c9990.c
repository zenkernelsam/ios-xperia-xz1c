// _vless_enc_create_padding @ 0x1004c9990
__int64 __fastcall vless_enc_create_padding(__int64 a1, _DWORD *a2, __int64 *a3, _DWORD *a4, __int64 *a5)
{
  unsigned __int64 v9; // x8
  __int64 v11; // x21
  unsigned __int64 v12; // x25
  __int64 v13; // x26
  int *v14; // x27
  int v15; // w0
  __int64 v16; // x8
  __int64 v17; // x22
  int *v18; // x23
  int v19; // w0
  __int64 v20; // x8
  int v21; // w0

  v9 = *(_QWORD *)(a1 + 136);
  if ( v9 )
  {
    LODWORD(v11) = 0;
    v12 = *(_QWORD *)(a1 + 240);
    *a3 = 0;
    if ( v9 >= 8 )
      v13 = 8;
    else
      v13 = v9;
    v14 = (int *)(a1 + 48);
    do
    {
      if ( *(v14 - 2) <= (int)vless_enc_rand_between(0, 100) )
        v15 = 0;
      else
        v15 = vless_enc_rand_between(*(v14 - 1), *v14);
      v16 = *a3;
      a2[*a3] = v15;
      *a3 = v16 + 1;
      v11 = (unsigned int)(v15 + v11);
      v14 += 3;
      --v13;
    }
    while ( v13 );
    *a5 = 0;
    if ( v12 >= 8 )
      v17 = 8;
    else
      v17 = v12;
    if ( v12 )
    {
      v18 = (int *)(a1 + 152);
      do
      {
        if ( *(v18 - 2) <= (int)vless_enc_rand_between(0, 100) )
          v19 = 0;
        else
          v19 = vless_enc_rand_between(*(v18 - 1), *v18);
        v20 = *a5;
        a4[*a5] = v19;
        *a5 = v20 + 1;
        v18 += 3;
        --v17;
      }
      while ( v17 );
    }
  }
  else
  {
    *a2 = vless_enc_rand_between(111, 1111);
    a2[1] = vless_enc_rand_between(0, 3333);
    *a3 = 2;
    if ( vless_enc_rand_between(0, 100) > 74 )
      v21 = 0;
    else
      v21 = vless_enc_rand_between(0, 111);
    *a4 = v21;
    *a5 = 1;
    return (unsigned int)(a2[1] + *a2);
  }
  return v11;
}
