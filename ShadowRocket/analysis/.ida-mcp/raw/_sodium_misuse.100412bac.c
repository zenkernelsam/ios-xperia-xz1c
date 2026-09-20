// _sodium_misuse @ 0x100412bac
void __fastcall __noreturn sodium_misuse(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v8; // x0
  timespec vars0; // [xsp+0h] [xbp+0h]

  atomic_store(0, dword_1008044C4);
  v8 = sodium_crit_enter(a1, a2, a3, a4, a5, a6, a7, a8, vars0);
  if ( *(_QWORD *)&dword_1008044C4[1] )
    (*(void (__fastcall **)(__int64))&dword_1008044C4[1])(v8);
  abort();
}
