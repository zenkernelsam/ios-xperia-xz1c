// -[DLWTailscaleSocket connect] @ 0x10012dfe8
void __cdecl -[DLWTailscaleSocket connect](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int64 *p_sessionGeneration; // x8
  unsigned __int64 v4; // x9
  void *v5; // x20
  _QWORD v6[4]; // [xsp+8h] [xbp-58h] BYREF
  id v7[2]; // [xsp+28h] [xbp-38h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  self->_sessionStarted = 1;
  p_sessionGeneration = &self->_sessionGeneration;
  do
  {
    v4 = __ldaxr(p_sessionGeneration);
    v5 = (void *)(v4 + 1);
  }
  while ( __stlxr(v4 + 1, p_sessionGeneration) );
  atomic_store(1u, (unsigned __int8 *)&self->_sessionActive);
  objc_initWeak(&location, self);
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10012E0D8;
  v6[3] = &unk_10071BF10;
  objc_copyWeak(v7, &location);
  v7[1] = v5;
  -[DLWTailscaleSocket fetchServerKeyWithCompletion:](self, "fetchServerKeyWithCompletion:", v6);
  objc_destroyWeak(v7);
  objc_destroyWeak(&location);
}
