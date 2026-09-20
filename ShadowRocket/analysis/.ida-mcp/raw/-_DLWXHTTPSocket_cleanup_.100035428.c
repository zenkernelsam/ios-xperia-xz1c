// -[DLWXHTTPSocket cleanup] @ 0x100035428
void __cdecl -[DLWXHTTPSocket cleanup](DLWXHTTPSocket *self, SEL a2)
{
  -[DLWXHTTPSocket setClosed:](self, "setClosed:", 1);
  -[DLWXHTTPSocket setSession:](self, "setSession:", 0);
}
