// _control_client_init @ 0x1003951bc
_OWORD *__fastcall control_client_init(_OWORD *a1, unsigned __int64 a2, __int128 *a3)
{
  _OWORD *result; // x0
  __int128 v6; // q0
  __int128 v7; // q1

  result = 0;
  if ( a1 && a2 >= 0x1F838 )
  {
    bzero(a1, 0x1F838u);
    if ( a3 )
    {
      v6 = *a3;
      v7 = a3[1];
      *((_QWORD *)a1 + 4) = *((_QWORD *)a3 + 4);
      *a1 = v6;
      a1[1] = v7;
    }
    *((_DWORD *)a1 + 10) = 0;
    return a1;
  }
  return result;
}
