/// Returns 1 when `out` was filled completely.
#[no_mangle]
pub unsafe extern "C" fn oodle_unpack(src:*const u8,n:usize,dst:*mut u8,cap:usize)->i32{
    let s=std::slice::from_raw_parts(src,n);let d=std::slice::from_raw_parts_mut(dst,cap);
    match oozextract::Extractor::new().read_from_slice(s,d){Ok(k) if k==cap=>1,_=>0}
}
