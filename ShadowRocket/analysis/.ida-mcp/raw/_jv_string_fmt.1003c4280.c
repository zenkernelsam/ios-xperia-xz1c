// _jv_string_fmt @ 0x1003c4280
__int64 jv_string_fmt(const char *a1, ...)
{
  va_list va; // [xsp+20h] [xbp+10h] BYREF

  va_start(va, a1);
  return jv_string_vfmt(a1, va);
}
