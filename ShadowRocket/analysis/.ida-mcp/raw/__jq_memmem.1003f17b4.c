// __jq_memmem @ 0x1003f17b4
// attributes: thunk
void *__cdecl _jq_memmem(const void *__big, size_t __big_len, const void *__little, size_t __little_len)
{
  return memmem(__big, __big_len, __little, __little_len);
}
