// _ngtcp2_fmt_write_str @ 0x100487700
__int64 __fastcall ngtcp2_fmt_write_str(__int64 a1, char *__s)
{
  size_t v4; // x2

  v4 = strlen(__s);
  return ngtcp2_cpymem(a1, __s, v4);
}
