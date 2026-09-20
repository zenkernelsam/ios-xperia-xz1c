// -[DLWURLProtocol deliverAvailableBodyData] @ 0x1000ca570
void __cdecl -[DLWURLProtocol deliverAvailableBodyData](DLWURLProtocol *self, SEL a2)
{
  void *v3; // x20
  void *v4; // x21

  v3 = -[NSMutableData copy](self->_body, "copy");
  -[NSMutableData setLength:](self->_body, "setLength:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol client](self, "client"));
  objc_msgSend(v4, "URLProtocol:didLoadData:", self, v3);
  objc_release(v4);
  objc_release(v3);
}
