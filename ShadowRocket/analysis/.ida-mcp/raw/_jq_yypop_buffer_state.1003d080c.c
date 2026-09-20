// _jq_yypop_buffer_state @ 0x1003d080c
void __fastcall jq_yypop_buffer_state(__int64 a1)
{
  __int64 v1; // x8
  void **v3; // x0
  __int64 v4; // x8
  __int64 v5; // x9
  __int64 v6; // x10
  _BYTE *v7; // x10

  v1 = *(_QWORD *)(a1 + 40);
  if ( v1 )
  {
    v3 = *(void ***)(v1 + 8LL * *(_QWORD *)(a1 + 24));
    if ( v3 )
    {
      jq_yy_delete_buffer(v3, a1);
      v4 = *(_QWORD *)(a1 + 24);
      *(_QWORD *)(*(_QWORD *)(a1 + 40) + 8 * v4) = 0;
      if ( v4 )
        *(_QWORD *)(a1 + 24) = --v4;
      v5 = *(_QWORD *)(a1 + 40);
      if ( v5 )
      {
        v6 = *(_QWORD *)(v5 + 8 * v4);
        if ( v6 )
        {
          *(_DWORD *)(a1 + 52) = *(_DWORD *)(v6 + 28);
          v7 = *(_BYTE **)(v6 + 16);
          *(_QWORD *)(a1 + 64) = v7;
          *(_QWORD *)(a1 + 128) = v7;
          *(_QWORD *)(a1 + 8) = **(_QWORD **)(v5 + 8 * v4);
          *(_BYTE *)(a1 + 48) = *v7;
          *(_DWORD *)(a1 + 80) = 1;
        }
      }
    }
  }
}
