// _masque_set_error @ 0x100447438
__int64 __fastcall masque_set_error(__int64 result, __int64 a2)
{
  __int64 v2; // x19
  const char *v3; // x0
  __int64 (__fastcall *v4)(_QWORD, __int64); // x2

  if ( result )
  {
    v2 = result;
    *(_DWORD *)(result + 148) = a2;
    if ( (_DWORD)a2 )
    {
      if ( *(_BYTE *)(result + 128) == 1 && *(_QWORD *)(result + 136) )
      {
        v3 = (const char *)masque_result_string(a2);
        result = masque_log_write(v2, 0, "%s", v3);
      }
      if ( *(_DWORD *)(v2 + 144) != 8 )
      {
        *(_DWORD *)(v2 + 144) = 8;
        v4 = *(__int64 (__fastcall **)(_QWORD, __int64))(v2 + 120);
        if ( v4 )
          return v4(*(_QWORD *)(v2 + 96), 8);
      }
    }
  }
  return result;
}
