// -[DLWHTTPRewriteManager parseHeaderRewriteWithString:] @ 0x1001d8bcc
void __cdecl -[DLWHTTPRewriteManager parseHeaderRewriteWithString:](DLWHTTPRewriteManager *self, SEL a2, id a3)
{
  _QWORD v3[5]; // [xsp+8h] [xbp-28h] BYREF

  v3[0] = _NSConcreteStackBlock;
  v3[1] = 3254779904LL;
  v3[2] = sub_1001D8C24;
  v3[3] = &unk_10071CEC0;
  v3[4] = self;
  objc_msgSend(a3, "enumerateLinesUsingBlock:", v3);
}
