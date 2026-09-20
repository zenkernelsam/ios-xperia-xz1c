// _ngtcp2_log_init @ 0x10048a1dc
_BYTE *__fastcall ngtcp2_log_init(
        _BYTE *result,
        _QWORD *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7)
{
  _BYTE *v12; // x22

  v12 = result;
  if ( a2 )
  {
    result = (_BYTE *)ngtcp2_encode_hex(result + 48, a2 + 1, *a2);
    *result = 0;
  }
  else
  {
    result[48] = 0;
  }
  *(_QWORD *)v12 = a3;
  *((_QWORD *)v12 + 1) = a4;
  v12[16] = -1;
  *((_QWORD *)v12 + 3) = a6;
  *((_QWORD *)v12 + 4) = a6;
  *((_QWORD *)v12 + 5) = a7;
  *((_QWORD *)v12 + 12) = a5;
  return result;
}
