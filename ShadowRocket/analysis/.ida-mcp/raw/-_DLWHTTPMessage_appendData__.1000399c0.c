// -[DLWHTTPMessage appendData:] @ 0x1000399c0
bool __cdecl -[DLWHTTPMessage appendData:](DLWHTTPMessage *self, SEL a2, id a3)
{
  id v5; // x19
  int v6; // w22

  v5 = objc_retain(a3);
  v6 = llhttp_execute(&self->_parser, objc_msgSend(objc_retainAutorelease(v5), "bytes"), objc_msgSend(v5, "length"));
  if ( v6 )
    objc_storeStrong((id *)&self->_errData, a3);
  else
    self->_location += (unsigned __int64)objc_msgSend(v5, "length");
  objc_release(v5);
  return v6 == 0;
}
