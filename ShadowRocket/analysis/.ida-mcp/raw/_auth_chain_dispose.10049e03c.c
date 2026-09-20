// _auth_chain_dispose @ 0x10049e03c
void __fastcall auth_chain_dispose(_QWORD *a1)
{
  __int64 v2; // x20
  void *v3; // x0
  void *v4; // x0
  _QWORD *v5; // x21
  _QWORD *v6; // x21
  _QWORD *v7; // x0
  _QWORD *v8; // x0

  v2 = a1[9];
  v3 = *(void **)(v2 + 16);
  if ( v3 )
  {
    *(_DWORD *)(v2 + 8) = 0;
    free(v3);
    *(_QWORD *)(v2 + 16) = 0;
  }
  v4 = *(void **)(v2 + 40);
  if ( v4 )
  {
    free(v4);
    *(_QWORD *)(v2 + 40) = 0;
  }
  if ( *(_DWORD *)(v2 + 120) )
  {
    v5 = *(_QWORD **)(v2 + 208);
    if ( v5 )
    {
      if ( *v5 )
      {
        sub_100266054(*v5);
        *v5 = 0;
        v5 = *(_QWORD **)(v2 + 208);
      }
      free(v5);
      *(_QWORD *)(v2 + 208) = 0;
    }
    v6 = *(_QWORD **)(v2 + 216);
    if ( v6 )
    {
      if ( *v6 )
      {
        sub_100266054(*v6);
        *v6 = 0;
        v6 = *(_QWORD **)(v2 + 216);
      }
      free(v6);
      *(_QWORD *)(v2 + 216) = 0;
    }
    *(_DWORD *)(v2 + 120) = 0;
  }
  v7 = *(_QWORD **)(v2 + 224);
  if ( v7 )
  {
    auth_chain_size_free(v7);
    *(_QWORD *)(v2 + 224) = 0;
  }
  v8 = *(_QWORD **)(v2 + 232);
  if ( v8 )
    auth_chain_size_free(v8);
  free((void *)v2);
  a1[9] = 0;
  dispose_obfs(a1);
}
