// +[DLWPermissions pause:] @ 0x10012c2cc
void __cdecl +[DLWPermissions pause:](id a1, SEL a2, signed __int64 a3)
{
  objc_msgSend(a1, "setBool:forType:", 0, a3);
}
