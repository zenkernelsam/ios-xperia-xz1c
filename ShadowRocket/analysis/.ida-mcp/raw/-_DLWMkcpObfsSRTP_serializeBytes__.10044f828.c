// -[DLWMkcpObfsSRTP serializeBytes:] @ 0x10044f828
void __cdecl -[DLWMkcpObfsSRTP serializeBytes:](DLWMkcpObfsSRTP *self, SEL a2, char *a3)
{
  -[DLWMkcpObfsSRTP setNumber:](self, "setNumber:", (unsigned __int16)(-[DLWMkcpObfsSRTP number](self, "number") + 1));
  *(_WORD *)a3 = __rev16(-[DLWMkcpObfsSRTP header](self, "header"));
  *((_WORD *)a3 + 1) = __rev16(-[DLWMkcpObfsSRTP number](self, "number"));
}
