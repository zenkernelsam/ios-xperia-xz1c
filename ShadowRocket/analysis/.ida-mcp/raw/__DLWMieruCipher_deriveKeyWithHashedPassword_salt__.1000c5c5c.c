// +[DLWMieruCipher deriveKeyWithHashedPassword:salt:] @ 0x1000c5c5c
id __cdecl +[DLWMieruCipher deriveKeyWithHashedPassword:salt:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x21
  id v6; // x22
  NSMutableData *v7; // x19
  const char *v8; // x20
  void *v9; // x23
  const uint8_t *v10; // x22
  void *v11; // x24

  v5 = objc_retain(a4);
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 32));
  v8 = (const char *)objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v9 = objc_msgSend(v6, "length");
  objc_release(v6);
  v10 = (const uint8_t *)objc_msgSend(objc_retainAutorelease(v5), "bytes");
  v11 = objc_msgSend(v5, "length");
  objc_release(v5);
  CCKeyDerivationPBKDF(
    2u,
    v8,
    (size_t)v9,
    v10,
    (size_t)v11,
    3u,
    0x40u,
    (uint8_t *)-[NSMutableData mutableBytes](objc_retainAutorelease(v7), "mutableBytes"),
    -[NSMutableData length](v7, "length"));
  return objc_autoreleaseReturnValue(v7);
}
