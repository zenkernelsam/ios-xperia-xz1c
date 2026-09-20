// -[DLWMkcpObfsWechat serializeBytes:] @ 0x10044f26c
void __cdecl -[DLWMkcpObfsWechat serializeBytes:](DLWMkcpObfsWechat *self, SEL a2, char *a3)
{
  __int64 v5; // x21

  *(_WORD *)a3 = 2209;
  v5 = -[DLWMkcpObfsWechat sn](self, "sn") + 1;
  -[DLWMkcpObfsWechat setSn:](self, "setSn:", v5);
  *(_DWORD *)(a3 + 2) = bswap32(v5);
  *(_DWORD *)(a3 + 6) = 403771392;
  *((_WORD *)a3 + 5) = 8752;
  a3[12] = 48;
}
