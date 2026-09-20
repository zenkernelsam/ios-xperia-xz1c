// _argon2id_hash_raw @ 0x10040dd28
__int64 __fastcall argon2id_hash_raw(
        int a1,
        int a2,
        int a3,
        __int64 a4,
        unsigned __int64 a5,
        __int64 a6,
        unsigned __int64 a7,
        void *a8,
        size_t __size)
{
  return argon2_hash(a1, a2, a3, a4, a5, a6, a7, a8, __size, 0, 0, 2u);
}
