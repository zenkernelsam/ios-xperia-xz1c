// -[DLWNetworkStats setValuesForKeysWithDictionary:] @ 0x1000cb2c4
void __cdecl -[DLWNetworkStats setValuesForKeysWithDictionary:](DLWNetworkStats *self, SEL a2, id a3)
{
  _QWORD v3[5]; // [xsp+8h] [xbp-28h] BYREF

  v3[0] = _NSConcreteStackBlock;
  v3[1] = 3254779904LL;
  v3[2] = sub_1000CB31C;
  v3[3] = &unk_10071AE40;
  v3[4] = self;
  objc_msgSend(a3, "enumerateKeysAndObjectsUsingBlock:", v3);
}
