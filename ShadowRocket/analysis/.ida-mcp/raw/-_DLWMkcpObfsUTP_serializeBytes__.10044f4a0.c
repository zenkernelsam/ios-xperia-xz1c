// -[DLWMkcpObfsUTP serializeBytes:] @ 0x10044f4a0
void __cdecl -[DLWMkcpObfsUTP serializeBytes:](DLWMkcpObfsUTP *self, SEL a2, char *a3)
{
  *(_WORD *)a3 = __rev16(-[DLWMkcpObfsUTP connectionId](self, "connectionId"));
  *((_WORD *)a3 + 1) = 1;
}
