// _auth_chain_e_get_rand_len @ 0x10049f054
__int64 __fastcall auth_chain_e_get_rand_len(__int64 a1, __int64 a2, int a3, unsigned __int64 *a4, __int64 a5)
{
  int v8; // w8
  int *v9; // x10
  __int64 v10; // x9
  __int64 v11; // x10
  __int64 v12; // x11
  unsigned int v13; // w12
  int v14; // w13

  shift128plus_init_from_bin_datalen(a4, a5, 16, a3);
  v8 = *(unsigned __int16 *)(a2 + 62) + a3;
  v9 = *(int **)(a1 + 224);
  v10 = *((_QWORD *)v9 + 1);
  v11 = *v9;
  if ( v8 >= *(_DWORD *)(v10 + 4 * v11 - 4) )
    return 0;
  if ( (int)v11 < 1 )
  {
    v12 = 0;
  }
  else
  {
    LODWORD(v12) = 0;
    do
    {
      v13 = (unsigned int)(v12 + v11) >> 1;
      v14 = *(_DWORD *)(v10 + 4LL * v13);
      if ( v14 < v8 )
        v12 = v13 + 1;
      else
        v12 = (unsigned int)v12;
      if ( v14 >= v8 )
        LODWORD(v11) = v13;
    }
    while ( (int)v12 < (int)v11 );
  }
  return (unsigned int)(*(_DWORD *)(v10 + 4 * v12) - v8);
}
