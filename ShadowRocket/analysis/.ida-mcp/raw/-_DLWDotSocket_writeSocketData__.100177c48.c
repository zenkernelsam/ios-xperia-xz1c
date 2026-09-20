// -[DLWDotSocket writeSocketData:] @ 0x100177c48 size=0xd8
void __cdecl -[DLWDotSocket writeSocketData:](DLWDotSocket *self, SEL a2, id a3)
{
  id v4; // x20
  char *v5; // x21
  _WORD *v6; // x22
  const void *v7; // x24
  void *v8; // x25
  NSData *v9; // x20

  v4 = objc_retain(a3);
  v5 = (char *)objc_msgSend(v4, "length");
  v6 = malloc((size_t)(v5 + 2));
  *v6 = bswap32((unsigned int)objc_msgSend(v4, "length")) >> 16;
  v7 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v8 = objc_msgSend(v4, "length");
  objc_release(v4);
  memcpy(v6 + 1, v7, (size_t)v8);
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
           &OBJC_CLASS___NSData,
           "dataWithBytesNoCopy:length:freeWhenDone:",
           v6,
           v5 + 2,
           1));
  -[DLWDobSocket writeSocketData:tag:](self, "writeSocketData:tag:", v9, 0);
  objc_release(v9);
}