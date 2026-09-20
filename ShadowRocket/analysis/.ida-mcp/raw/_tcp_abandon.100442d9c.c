// _tcp_abandon @ 0x100442d9c
__int64 __fastcall tcp_abandon(__int64 result, int a2)
{
  __int64 v2; // x19
  int v3; // w8
  __int64 v4; // x21
  __int64 v5; // x22
  __int64 v6; // x20
  __int64 v7; // x23
  bool v9; // w24
  __int64 *v10; // x9
  __int64 v11; // x8
  __int64 v12; // x9
  _QWORD *v13; // x0
  _QWORD *v14; // x25
  _QWORD *v15; // x0
  _QWORD *v16; // x25
  _QWORD *v17; // x0
  _QWORD *v18; // x25
  __int64 (__fastcall *v19)(__int64, __int64); // [xsp+8h] [xbp-48h]

  if ( result )
  {
    v2 = result;
    v3 = *(_DWORD *)(result + 72);
    if ( v3 == 10 )
    {
      tcp_pcb_remove(&tcp_tw_pcbs, result);
      return memp_free(0, (_QWORD *)v2);
    }
    else
    {
      v4 = *(unsigned int *)(result + 136);
      v5 = *(unsigned int *)(result + 92);
      v6 = *(_QWORD *)(result + 64);
      v7 = *(unsigned __int16 *)(result + 78);
      v19 = *(__int64 (__fastcall **)(__int64, __int64))(result + 240);
      if ( v3 )
      {
        tcp_pcb_remove(&tcp_active_pcbs, result);
        tcp_active_pcbs_changed = 1;
        v9 = a2 == 0;
      }
      else
      {
        if ( *(_WORD *)(result + 78) )
        {
          v10 = &tcp_bound_pcbs;
          v11 = tcp_bound_pcbs;
          if ( tcp_bound_pcbs == result )
          {
LABEL_11:
            *v10 = *(_QWORD *)(v11 + 56);
          }
          else
          {
            while ( v11 )
            {
              v12 = v11;
              v11 = *(_QWORD *)(v11 + 56);
              if ( v11 == result )
              {
                v10 = (__int64 *)(v12 + 56);
                v11 = result;
                goto LABEL_11;
              }
            }
          }
          v7 = 0;
          *(_QWORD *)(result + 56) = 0;
        }
        v9 = 1;
      }
      v13 = *(_QWORD **)(v2 + 176);
      if ( v13 )
      {
        do
        {
          v14 = (_QWORD *)*v13;
          tcp_seg_free();
          v13 = v14;
        }
        while ( v14 );
      }
      v15 = *(_QWORD **)(v2 + 168);
      if ( v15 )
      {
        do
        {
          v16 = (_QWORD *)*v15;
          tcp_seg_free();
          v15 = v16;
        }
        while ( v16 );
      }
      v17 = *(_QWORD **)(v2 + 184);
      if ( v17 )
      {
        do
        {
          v18 = (_QWORD *)*v17;
          tcp_seg_free();
          v17 = v18;
        }
        while ( v18 );
      }
      if ( !v9 )
        tcp_rst(v2, v4, v5, v2, v2 + 24, v7, *(unsigned __int16 *)(v2 + 80));
      result = memp_free(0, (_QWORD *)v2);
      if ( v19 )
        return v19(v6, 4294967283LL);
    }
  }
  return result;
}
