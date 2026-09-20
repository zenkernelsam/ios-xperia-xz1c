// -[DLWMieruCipher decrypt:error:] @ 0x1000c6da8
id __cdecl -[DLWMieruCipher decrypt:error:](DLWMieruCipher *self, SEL a2, id a3, id *a4)
{
  id v7; // x0
  id v8; // x20
  void *v9; // x22
  void *v10; // x23

  v7 = objc_retainAutorelease(a3);
  v8 = objc_retain(a3);
  v9 = objc_msgSend(v8, "bytes");
  v10 = objc_msgSend(v8, "length");
  objc_release(v8);
  return -[DLWMieruCipher decryptBytes:length:advanceState:error:](
           self,
           "decryptBytes:length:advanceState:error:",
           v9,
           v10,
           1,
           a4);
}
