"""Exercise the compiled C confirmation/close policy without a console."""
import ctypes as C,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from preview import Engine,Observation,Core,Actions,CALL

class Flow(C.Structure):
    _fields_=[(s,C.c_int) for s in 'active target previous attempted stable'.split()]+[('app_id',C.c_uint32),('deadline',C.c_uint64),('title',C.c_char*16)]
CLOSE=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.c_char_p)

class CloseTests(unittest.TestCase):
    def setUp(self):
        self.e=Engine();self.e.obs.game_busy=1;self.flow=Flow();self.closed=[];self.result=0
        self.cb=CLOSE(lambda _,app,title:self.close(app,title));lib=self.e.lib
        lib.sk_close_begin.argtypes=[C.POINTER(Flow),C.POINTER(Core),C.POINTER(Observation),C.c_int,C.c_uint32,C.c_char_p]
        lib.sk_close_tick.argtypes=[C.POINTER(Flow),C.POINTER(Core),C.POINTER(Observation),C.c_uint64,C.POINTER(Actions),CLOSE]
        lib.sk_close_authorized.argtypes=[C.c_char_p,C.c_char_p,C.c_uint64,C.c_uint64,C.c_int,C.c_int,C.c_int]
    def close(self,app,title):self.closed.append((app,title));return self.result
    def begin(self,target=2):return self.e.lib.sk_close_begin(C.byref(self.flow),C.byref(self.e.core),C.byref(self.e.obs),target,123,b'PPSA12345')
    def tick(self,now=1000):self.e.lib.sk_close_tick(C.byref(self.flow),C.byref(self.e.core),C.byref(self.e.obs),now,C.byref(self.e.actions),self.cb)
    def test_explicit_matching_fresh_confirmation_only(self):
        good=b'0'*32;fn=self.e.lib.sk_close_authorized
        self.assertEqual(fn(good,good,3000,1000,2,2,1),1)
        for args in [(good,good,3000,3000,2,2,1),(good,good,3000,1000,2,2,0),(good,good,3000,1000,1,2,1),(b'1'*32,good,3000,1000,2,2,1),(b'',good,3000,1000,2,2,1)]:self.assertEqual(fn(*args),0)
    def test_close_pinned_game_once_then_two_clear_observations(self):
        self.assertEqual(self.begin(),202);self.assertEqual(self.closed,[]);self.tick()
        self.assertEqual(self.closed,[(123,b'PPSA12345')]);self.assertEqual(self.e.events,[('prepare',2)])
        self.tick(1100);self.assertEqual(len(self.closed),1);self.assertEqual(self.e.core.phase,0)
        self.e.obs.game_busy=0;self.tick(1200);self.assertEqual(self.e.core.phase,0)
        self.tick(1300);self.assertEqual(self.e.core.phase,1)
        self.e.lib.sk_tick(C.byref(self.e.core),C.byref(self.e.obs),1400,C.byref(self.e.actions))
        self.assertIn(('stop',1),self.e.events)
    def test_reappearing_game_resets_clear_observations(self):
        self.begin();self.tick();self.e.obs.game_busy=0;self.tick(1100);self.e.obs.game_busy=1;self.tick(1200)
        self.e.obs.game_busy=0;self.tick(1300);self.assertEqual(self.e.core.phase,0);self.tick(1400);self.assertEqual(self.e.core.phase,1)
    def test_failed_close_keeps_manager(self):
        self.result=-1;self.begin();self.tick();self.assertEqual(self.e.core.phase,6);self.assertFalse(self.flow.active);self.assertFalse(any(k=='stop' for k,_ in self.e.events))
    def test_unavailable_target_does_not_close_game(self):
        self.e.callbacks[0]=CALL(lambda *_:-1);self.e.actions.prepare=self.e.callbacks[0];self.begin();self.tick();self.assertEqual(self.closed,[]);self.assertEqual(self.e.core.phase,6)
    def test_timeout_never_stops_manager(self):
        self.begin();self.tick();self.tick(21001);self.assertEqual(self.e.core.phase,6);self.assertFalse(any(k=='stop' for k,_ in self.e.events))
    def test_manager_changed_aborts_before_close(self):
        self.begin();self.e.obs.shadow=0;self.e.obs.kraken=1;self.tick();self.assertEqual(self.closed,[]);self.assertEqual(self.e.core.phase,6)
    def test_unknown_or_conflicting_state_refused(self):
        self.e.obs.known=0;self.assertEqual(self.begin(),409);self.e.obs.known=1;self.e.obs.kraken=1;self.assertEqual(self.begin(),409)
    def test_repeated_request_does_not_close_twice(self):
        self.assertEqual(self.begin(),202);self.assertEqual(self.begin(),409);self.tick();self.tick();self.assertEqual(len(self.closed),1)
    def test_transient_operation_after_close_waits(self):
        self.begin();self.tick();self.e.obs.operation_busy=1;self.tick(1500);self.assertTrue(self.flow.active)
        self.e.obs.operation_busy=self.e.obs.game_busy=0;self.tick(1600);self.tick(1700);self.assertEqual(self.e.core.phase,1)
    def test_operation_before_close_refused(self):
        self.e.obs.operation_busy=1;self.assertEqual(self.begin(),409);self.assertEqual(self.closed,[])

if __name__=='__main__':unittest.main(verbosity=2)
