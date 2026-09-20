// -[GCDSSLSessionCache method] @ 0x100232df0 size=0xac
bio_method_st *__cdecl -[GCDSSLSessionCache method](GCDSSLSessionCache *self, SEL a2)
{
  bio_method_st *biom; // x20

  os_unfair_lock_lock(&self->_lock);
  biom = self->biom;
  if ( !biom )
  {
    self->biom = (bio_method_st *)sub_1002A398C(1, "GCDAsyncSocket");
    sub_1002A3A60();
    sub_1002A3A3C(self->biom, sub_100232F44);
    sub_1002A3B38(self->biom, sub_100232FE4);
    sub_1002A3A84(self->biom, sub_100233018);
    sub_1002A39F4(self->biom, sub_100233068);
    sub_1002A3A18(self->biom, sub_1002330B4);
    biom = self->biom;
  }
  os_unfair_lock_unlock(&self->_lock);
  return biom;
}