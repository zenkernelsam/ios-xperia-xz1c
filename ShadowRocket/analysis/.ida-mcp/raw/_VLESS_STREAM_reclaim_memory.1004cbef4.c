// _VLESS_STREAM_reclaim_memory @ 0x1004cbef4
void __fastcall VLESS_STREAM_reclaim_memory(__int64 a1, int a2)
{
  void *v3; // x0
  _QWORD *v4; // x20
  void *v5; // x0
  void *v6; // x0
  void *v7; // x0
  void *v8; // x0
  void *v9; // x0
  _QWORD *v10; // x19
  void *v11; // t1

  if ( a1 )
  {
    if ( a2 )
    {
      v4 = (_QWORD *)(a1 + 104);
      v3 = *(void **)(a1 + 104);
      if ( v3 && !*(_QWORD *)(a1 + 120) )
      {
        free(v3);
        *(_QWORD *)(a1 + 128) = 0;
        *v4 = 0;
        *(_QWORD *)(a1 + 112) = 0;
      }
      v5 = *(void **)(a1 + 80);
      if ( v5 && !*(_QWORD *)(a1 + 88) )
      {
        free(v5);
        *(_QWORD *)(a1 + 80) = 0;
        *(_QWORD *)(a1 + 96) = 0;
      }
      v6 = *(void **)(a1 + 152);
      if ( v6 && !*(_QWORD *)(a1 + 168) )
      {
        free(v6);
        *(_QWORD *)(a1 + 176) = 0;
        *(_QWORD *)(a1 + 152) = 0;
        *(_QWORD *)(a1 + 160) = 0;
      }
      v7 = *(void **)(a1 + 184);
      if ( v7 && !*(_QWORD *)(a1 + 200) )
      {
        free(v7);
        *(_QWORD *)(a1 + 208) = 0;
        *(_QWORD *)(a1 + 184) = 0;
        *(_QWORD *)(a1 + 192) = 0;
        *(_DWORD *)(a1 + 40) &= ~0x4000u;
      }
      v8 = *(void **)(a1 + 136);
      if ( v8 )
      {
        free(v8);
        *(_QWORD *)(a1 + 136) = 0;
        *(_QWORD *)(a1 + 144) = 0;
      }
      v11 = *(void **)(a1 + 216);
      v10 = (_QWORD *)(a1 + 216);
      v9 = v11;
      if ( v11 )
      {
        free(v9);
        *v10 = 0;
        v10[1] = 0;
      }
    }
    else
    {
      sub_1004CBFD4();
    }
  }
}
