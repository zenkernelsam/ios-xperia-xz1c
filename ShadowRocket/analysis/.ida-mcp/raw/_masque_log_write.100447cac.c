// _masque_log_write @ 0x100447cac
__int64 masque_log_write(__int64 result, __int64 a2, const char *a3, ...)
{
  __int64 v3; // x20
  char __str[512]; // [xsp+8h] [xbp-228h] BYREF
  va_list va; // [xsp+240h] [xbp+10h] BYREF

  va_start(va, a3);
  if ( result )
  {
    v3 = result;
    if ( *(_BYTE *)(result + 128) == 1 )
    {
      if ( a3 )
      {
        if ( *(_QWORD *)(result + 136) )
        {
          vsnprintf(__str, 0x200u, a3, va);
          return (*(__int64 (__fastcall **)(_QWORD, __int64, char *))(v3 + 136))(*(_QWORD *)(v3 + 96), a2, __str);
        }
      }
    }
  }
  return result;
}
