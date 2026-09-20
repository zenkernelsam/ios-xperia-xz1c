// _VLESS_ENC_free @ 0x1004c94ac
void __fastcall VLESS_ENC_free(__int64 a1, __int64 a2)
{
  __int64 v3; // x20
  unsigned int v4; // w8
  unsigned int v5; // w8
  __int64 v6; // x0
  __int64 v7; // x0
  __int64 v8; // x1
  __int64 v9; // x1
  __int64 v10; // x8
  void *v11; // x0
  __int64 v12; // x1
  void *v13; // x0
  __int64 v14; // x0
  __int64 v15; // x1
  __int64 v16; // x0
  __int64 v17; // x1

  if ( a1 )
  {
    v3 = *(_QWORD *)(a1 + 8);
    do
    {
      v4 = __ldaxr((unsigned int *)a1);
      v5 = v4 - 1;
    }
    while ( __stlxr(v5, (unsigned int *)a1) );
    if ( !v5 )
    {
      v6 = *(_QWORD *)(a1 + 16);
      if ( v6 )
        sub_1002A2E90(v6);
      v7 = *(_QWORD *)(a1 + 24);
      if ( v7 )
        sub_1002A2E90(v7);
      vless_enc_aead_free(*(_DWORD **)(a1 + 216), a2);
      vless_enc_aead_free(*(_DWORD **)(a1 + 224), v8);
      vless_enc_aead_free(*(_DWORD **)(a1 + 232), v9);
      v10 = *(_QWORD *)(a1 + 208);
      if ( v10 )
      {
        v11 = *(void **)v10;
        if ( *(_QWORD *)v10 )
        {
          v12 = *(_QWORD *)(v10 + 8);
          if ( v12 )
          {
            sub_1002DC078(v11, v12);
            v11 = **(void ***)(a1 + 208);
          }
        }
        free(v11);
        v13 = *(void **)(a1 + 208);
        if ( v13 )
        {
          sub_1002DC078(v13, 10400);
          v13 = *(void **)(a1 + 208);
        }
        free(v13);
      }
      v14 = *(_QWORD *)(a1 + 896);
      if ( v14 )
      {
        v15 = *(_QWORD *)(a1 + 904);
        if ( v15 )
          sub_1002DC078(v14, v15);
      }
      v16 = *(_QWORD *)(a1 + 872);
      if ( v16 )
      {
        v17 = *(_QWORD *)(a1 + 880);
        if ( v17 )
          sub_1002DC078(v16, v17);
      }
      free(*(void **)(a1 + 896));
      free(*(void **)(a1 + 920));
      free(*(void **)(a1 + 952));
      free(*(void **)(a1 + 976));
      free(*(void **)(a1 + 872));
      sub_1002DC078(a1 + 52, 16);
      sub_1002DC078(a1 + 68, 32);
      sub_1002DC078(a1 + 100, 96);
      sub_1002DC078(a1 + 856, 16);
      sub_1002DC078(a1 + 240, 616);
      sub_1002DC078(a1, 1048);
      VLESS_ENC_CTX_free(v3);
      free((void *)a1);
    }
  }
}
