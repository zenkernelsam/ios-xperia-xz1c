// -[DLWHTTP2H1ConnectionWrapper resetForStream:] @ 0x1000edf04
void __cdecl -[DLWHTTP2H1ConnectionWrapper resetForStream:](DLWHTTP2H1ConnectionWrapper *self, SEL a2, int a3)
{
  NSString *currentHeaderName; // x0
  NSString *currentHeaderValue; // x0
  NSMutableArray *v6; // x20
  NSMutableData *v7; // x20

  self->_streamId = a3;
  self->_isField = 0;
  self->_isValue = 0;
  currentHeaderName = self->_currentHeaderName;
  self->_currentHeaderName = 0;
  objc_release(currentHeaderName);
  currentHeaderValue = self->_currentHeaderValue;
  self->_currentHeaderValue = 0;
  objc_release(currentHeaderValue);
  self->_didNotifyClose = 0;
  -[DLWHTTP2H1ConnectionWrapper setIsRequestComplete:](self, "setIsRequestComplete:", 0);
  -[DLWHTTP2H1ConnectionWrapper setIsResponseComplete:](self, "setIsResponseComplete:", 0);
  -[DLWHTTP2H1ConnectionWrapper setIsIdle:](self, "setIsIdle:", 0);
  -[DLWHTTP2H1ConnectionWrapper setKeepAlive:](self, "setKeepAlive:", 0);
  -[DLWHTTP2H1ConnectionWrapper setError:](self, "setError:", 0);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1ConnectionWrapper responseHeaders](self, "responseHeaders"));
  -[NSMutableArray removeAllObjects](v6, "removeAllObjects");
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1ConnectionWrapper responseBody](self, "responseBody"));
  -[NSMutableData setLength:](v7, "setLength:", 0);
  objc_release(v7);
  llhttp_init(&self->_parser, 2, &off_10071B6A8);
  self->_parser.data = self;
}
