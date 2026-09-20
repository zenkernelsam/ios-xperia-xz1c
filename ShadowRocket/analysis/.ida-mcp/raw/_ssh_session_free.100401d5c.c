// _ssh_session_free @ 0x100401d5c size=0x14c
void __fastcall ssh_session_free(__int64 a1)
{
  __int64 v2; // x20
  unsigned __int64 v3; // x21
  __int64 v4; // x22
  void **v5; // x0
  __int64 *v6; // x0
  _QWORD *v7; // x0
  _QWORD *v8; // x0
  void *v9; // x0
  void *v10; // x0
  void *v11; // x0
  void *v12; // x0
  _QWORD *i; // x0

  if ( a1 )
  {
    v2 = a1 + 196608;
    if ( *(_QWORD *)(a1 + 198776) )
    {
      v3 = 0;
      v4 = *(_QWORD *)(a1 + 198808);
      do
      {
        if ( *(_BYTE *)(*(_QWORD *)(v2 + 2184) + v3) )
        {
          v5 = *(void ***)(*(_QWORD *)(v2 + 2176) + 8 * v3);
          if ( v5 )
          {
            if ( v5[6] )
            {
              free(v5[6]);
              v5 = *(void ***)(*(_QWORD *)(v2 + 2176) + 8 * v3);
            }
            free(v5);
          }
        }
        ++v3;
      }
      while ( !(v3 >> v4) );
      free(*(void **)(v2 + 2168));
    }
    sub_100405BB8(a1 + 1832, *(unsigned int *)(a1 + 848));
    sub_100405BB8(a1 + 1840, *(unsigned int *)(a1 + 852));
    *(_DWORD *)(a1 + 1864) = 0;
    *(_OWORD *)(a1 + 1848) = 0u;
    sub_100401EEC(a1);
    sub_100405C18(a1);
    *(_DWORD *)(a1 + 896) = 0;
    *(_OWORD *)(a1 + 960) = 0u;
    *(_OWORD *)(a1 + 976) = 0u;
    *(_OWORD *)(a1 + 992) = 0u;
    v6 = *(__int64 **)(a1 + 792);
    if ( v6 )
      ssh_dh_free(v6);
    v7 = *(_QWORD **)(a1 + 800);
    if ( v7 )
      ssh_x25519_free(v7);
    v8 = *(_QWORD **)(a1 + 808);
    if ( v8 )
      ssh_ecdh_free(v8);
    v9 = *(void **)(a1 + 760);
    if ( v9 )
      free(v9);
    v10 = *(void **)(a1 + 776);
    if ( v10 )
      free(v10);
    v11 = *(void **)(a1 + 824);
    if ( v11 )
      free(v11);
    v12 = *(void **)(a1 + 1048);
    if ( v12 )
      free(v12);
    sub_100401F4C(a1);
    for ( i = *(_QWORD **)(a1 + 456); ; *(_QWORD *)(a1 + 96) = i[2] )
    {
      free(i);
      i = *(_QWORD **)(a1 + 96);
      if ( !i )
        break;
    }
    free((void *)a1);
  }
}