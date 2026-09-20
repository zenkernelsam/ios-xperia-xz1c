// -[DLWMkcpObfsDTLS serializeBytes:] @ 0x10044f5cc
void __cdecl -[DLWMkcpObfsDTLS serializeBytes:](DLWMkcpObfsDTLS *self, SEL a2, char *a3)
{
  *(_WORD *)a3 = -489;
  a3[2] = -3;
  a3[3] = -[DLWMkcpObfsDTLS epoch](self, "epoch") >> 8;
  a3[4] = (unsigned __int8)-[DLWMkcpObfsDTLS epoch](self, "epoch");
  *(_WORD *)(a3 + 5) = 0;
  a3[7] = -[DLWMkcpObfsDTLS sequence](self, "sequence") >> 24;
  a3[8] = -[DLWMkcpObfsDTLS sequence](self, "sequence") >> 16;
  a3[9] = (unsigned __int16)-[DLWMkcpObfsDTLS sequence](self, "sequence") >> 8;
  a3[10] = (unsigned __int8)-[DLWMkcpObfsDTLS sequence](self, "sequence");
  -[DLWMkcpObfsDTLS setSequence:](self, "setSequence:", -[DLWMkcpObfsDTLS sequence](self, "sequence") + 1);
  a3[11] = -[DLWMkcpObfsDTLS length](self, "length") >> 8;
  a3[12] = (unsigned __int8)-[DLWMkcpObfsDTLS length](self, "length");
  -[DLWMkcpObfsDTLS setLength:](self, "setLength:", (unsigned __int16)(-[DLWMkcpObfsDTLS length](self, "length") + 17));
  if ( (unsigned int)-[DLWMkcpObfsDTLS length](self, "length") >= 0x65 )
    -[DLWMkcpObfsDTLS setLength:](
      self,
      "setLength:",
      (unsigned __int16)(-[DLWMkcpObfsDTLS length](self, "length") - 50));
}
