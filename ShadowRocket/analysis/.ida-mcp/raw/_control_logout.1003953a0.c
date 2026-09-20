// _control_logout @ 0x1003953a0
__int64 __fastcall control_logout(__int64 result)
{
  __int64 (__fastcall *v1)(_QWORD, _QWORD, _QWORD); // x3

  if ( result )
  {
    *(_DWORD *)(result + 40) = 0;
    *(_BYTE *)(result + 128040) = 0;
    *(_BYTE *)(result + 556) = 0;
    v1 = *(__int64 (__fastcall **)(_QWORD, _QWORD, _QWORD))(result + 8);
    if ( v1 )
      return v1(*(_QWORD *)result, 0, 0);
  }
  return result;
}
