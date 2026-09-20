// -[DLWDNSContext removeExpiredObjects] @ 0x1001c3898
void __cdecl -[DLWDNSContext removeExpiredObjects](DLWDNSContext *self, SEL a2)
{
  CFAbsoluteTime Current; // d0
  GCDLinkedMap *cacheMap; // x0
  _QWORD v5[5]; // [xsp+8h] [xbp-38h] BYREF

  os_unfair_lock_lock(&self->_lock);
  Current = CFAbsoluteTimeGetCurrent();
  cacheMap = self->_cacheMap;
  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3221225472LL;
  v5[2] = sub_1001C390C;
  v5[3] = &unk_10071DB20;
  *(CFAbsoluteTime *)&v5[4] = Current;
  -[GCDLinkedMap removeKeysAndObjectsUsingBlock:](cacheMap, "removeKeysAndObjectsUsingBlock:", v5);
  os_unfair_lock_unlock(&self->_lock);
}
