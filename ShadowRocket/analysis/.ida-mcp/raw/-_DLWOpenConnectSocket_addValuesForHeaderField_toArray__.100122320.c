// -[DLWOpenConnectSocket addValuesForHeaderField:toArray:] @ 0x100122320
void __cdecl -[DLWOpenConnectSocket addValuesForHeaderField:toArray:](DLWOpenConnectSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x22
  DLWHTTPMessage *v8; // x21
  id v9; // x20

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valuesForHeaderField:](v8, "valuesForHeaderField:", v7));
  objc_release(v7);
  objc_release(v8);
  if ( v9 )
    objc_msgSend(v6, "addObjectsFromArray:", v9);
  objc_release(v9);
  objc_release(v6);
}
