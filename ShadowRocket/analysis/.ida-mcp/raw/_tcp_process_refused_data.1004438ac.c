// _tcp_process_refused_data @ 0x1004438ac
__int64 __fastcall tcp_process_refused_data(__int64 a1)
{
  __int64 v2; // x20
  char v3; // w21
  __int64 (__fastcall *v4)(_QWORD, __int64, __int64, _QWORD); // x8
  int v5; // w0
  int v6; // w8
  unsigned int (__fastcall *v7)(_QWORD, __int64, _QWORD, _QWORD); // x8

  if ( a1 )
  {
    v2 = *(_QWORD *)(a1 + 192);
    v3 = *(_BYTE *)(v2 + 21);
    *(_QWORD *)(a1 + 192) = 0;
    v4 = *(__int64 (__fastcall **)(_QWORD, __int64, __int64, _QWORD))(a1 + 216);
    if ( v4 )
      v5 = v4(*(_QWORD *)(a1 + 64), a1, v2, 0);
    else
      v5 = tcp_recv_null();
    if ( v5 != -13 )
    {
      if ( (_BYTE)v5 )
      {
        *(_QWORD *)(a1 + 192) = v2;
        LOBYTE(v5) = -5;
      }
      else
      {
        if ( (v3 & 0x20) == 0 )
          goto LABEL_15;
        v6 = *(unsigned __int16 *)(a1 + 96);
        if ( v6 != 0xFFFF )
          *(_WORD *)(a1 + 96) = v6 + 1;
        v7 = *(unsigned int (__fastcall **)(_QWORD, __int64, _QWORD, _QWORD))(a1 + 216);
        if ( v7 && v7(*(_QWORD *)(a1 + 64), a1, 0, 0) == -13 )
          LOBYTE(v5) = -13;
        else
LABEL_15:
          LOBYTE(v5) = 0;
      }
    }
  }
  else
  {
    LOBYTE(v5) = -16;
  }
  return (unsigned int)(char)v5;
}
