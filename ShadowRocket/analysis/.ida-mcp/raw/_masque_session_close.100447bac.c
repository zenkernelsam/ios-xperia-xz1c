// _masque_session_close @ 0x100447bac size=0xcc
__int64 __fastcall masque_session_close(__int64 a1, __int64 a2, __int64 a3)
{
  void (__fastcall *v6)(_QWORD, __int64); // x8
  void (__fastcall *v7)(_QWORD, __int64); // x8
  __int64 v8; // x20
  __int64 v10; // x0

  if ( !a1 )
    return 4294967294LL;
  if ( (*(_DWORD *)(a1 + 144) & 0xFFFFFFFE) != 6 )
  {
    *(_DWORD *)(a1 + 144) = 6;
    v6 = *(void (__fastcall **)(_QWORD, __int64))(a1 + 120);
    if ( v6 )
      v6(*(_QWORD *)(a1 + 96), 6);
    if ( !*(_DWORD *)a1 )
    {
      if ( *(_QWORD *)(a1 + 528) )
      {
        v10 = masque_quic_close(a1, a2, a3);
        if ( (_DWORD)v10 )
        {
          v8 = v10;
          masque_set_error(a1, v10);
          return v8;
        }
      }
    }
    if ( *(_DWORD *)(a1 + 144) != 7 )
    {
      *(_DWORD *)(a1 + 144) = 7;
      v7 = *(void (__fastcall **)(_QWORD, __int64))(a1 + 120);
      if ( v7 )
        v7(*(_QWORD *)(a1 + 96), 7);
    }
  }
  return 0;
}