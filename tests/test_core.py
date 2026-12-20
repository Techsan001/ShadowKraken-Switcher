"""Exercise the exact C switch engine used by the PS5 ELF (not a Python replica)."""
import sys,ctypes as C,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from preview import Engine,Observation
class SwitchTests(unittest.TestCase):
    def setUp(self):self.e=Engine();self.e.core.delay=3;self.now=1000
    def request(self,target=2):return self.e.lib.sk_request(C.byref(self.e.core),C.byref(self.e.obs),target)
    def tick(self,dt=100):
        self.now+=dt
        self.e.lib.sk_tick(C.byref(self.e.core),C.byref(self.e.obs),self.now,C.byref(self.e.actions))
    def stopped(self):
        self.e.obs.shadow=self.e.obs.kraken=self.e.obs.mounts=0
        self.tick();self.tick()
    def test_roundtrip(self):
        for target in [2,1]:
            self.assertEqual(self.request(target),202);self.tick()
            self.assertEqual(self.e.events[-2:],[('prepare',target),('stop',3-target)])
            self.stopped();self.assertEqual(self.e.core.phase,3)
            self.tick(2999);self.assertNotEqual(self.e.core.phase,4)
            self.tick(1);self.assertEqual(self.e.events[-1],('launch',target))
            self.e.obs.shadow=int(target==1);self.e.obs.kraken=int(target==2)
            self.e.obs.shadow_ready=int(target==1);self.e.obs.kraken_ready=int(target==2)
            self.tick();self.assertEqual(self.e.core.phase,5)
    def test_busy_game_never_stopped(self):
        self.e.obs.game_busy=1;self.assertEqual(self.request(),409);self.assertEqual(self.e.events,[])
    def test_double_click(self):
        self.assertEqual(self.request(),202);self.assertEqual(self.request(),409)
    def test_already_selected(self):self.assertEqual(self.request(1),409)
    def test_unknown_state(self):
        self.e.obs.known=0;self.assertEqual(self.request(),409)
    def test_both_managers(self):
        self.e.obs.kraken=1;self.assertEqual(self.request(),409)
    def pair(self):
        self.e.obs=Observation(1,1,1,0,0,4,1,1)
    def keep(self,target):
        return self.e.lib.sk_request_keep(C.byref(self.e.core),C.byref(self.e.obs),target)
    def test_keep_only_stops_the_other_manager_in_either_direction(self):
        for target in (1,2):
            with self.subTest(target=target):
                self.setUp();self.pair()
                self.assertEqual(self.keep(target),202)
                self.assertEqual(self.keep(target),409)
                self.tick()
                self.assertEqual(self.e.events,[('stop_other',3-target)])
                self.assertEqual(self.e.state()['active'],'both')
                if target==1:self.e.obs.kraken=self.e.obs.kraken_ready=0
                else:self.e.obs.shadow=self.e.obs.shadow_ready=0
                self.tick()
                self.assertTrue(self.e.state()['busy'])
                self.tick()
                self.assertEqual(self.e.core.phase,5)
                self.assertEqual(self.e.state()['active'],('shadow','kraken')[target-1])
                self.tick(90001)
                self.assertEqual(self.e.events,[('stop_other',3-target)])
    def test_keep_refused_stop_stays_both_and_can_retry(self):
        self.pair();self.e.stop_other_result=-1
        self.assertEqual(self.keep(2),202);self.tick()
        state=self.e.state()
        self.assertEqual(state['active'],'both')
        self.assertTrue(state['error'])
        self.assertFalse(state['busy'])
        self.assertTrue(state['can_keep'])
        self.assertEqual(self.e.events,[('stop_other',1)])
        self.assertEqual(self.keep(1),202)
    def test_keep_ack_without_process_exit_fails_even_if_service_is_down(self):
        self.pair();self.assertEqual(self.keep(1),202);self.tick()
        self.e.obs.kraken_ready=0
        self.tick(60001)
        self.assertEqual(self.e.state()['active'],'both')
        self.assertTrue(self.e.state()['error'])
        self.assertEqual(self.e.events,[('stop_other',2)])
    def test_keep_requires_exact_idle_pair_at_request_and_at_stop(self):
        self.assertEqual(self.keep(2),409)
        self.pair()
        self.assertEqual(self.keep(0),400)
        invalid_pair={'game_busy':1,'operation_busy':1,'shadow':2,'known':0,'kraken_ready':0}
        for field,value in invalid_pair.items():
            with self.subTest(field=field):
                self.pair()
                setattr(self.e.obs,field,value)
                self.assertEqual(self.keep(2),409)
        self.pair();self.assertEqual(self.keep(2),202)
        self.e.obs.kraken=0
        self.tick()
        self.assertTrue(self.e.state()['error'])
        self.assertEqual(self.e.events,[])
    def test_duplicate_process(self):
        self.e.obs.shadow=2;self.assertEqual(self.request(),409)
    def test_no_service_confirmation(self):
        self.e.obs.shadow_ready=0;self.assertEqual(self.request(),409)
    def test_stop_not_inferred_from_dead_port(self):
        self.assertEqual(self.request(),202);self.tick();self.e.obs.shadow_ready=0
        self.tick(3000);self.assertEqual(self.e.core.phase,2)
        self.tick(60000);self.assertEqual(self.e.core.phase,6)
        self.assertFalse(any(k=='launch' for k,_ in self.e.events))
    def test_mounts_must_disappear(self):
        self.assertEqual(self.request(),202);self.tick();self.e.obs.shadow=0
        self.tick(61000);self.assertEqual(self.e.core.phase,6)
        self.assertFalse(any(k=='launch' for k,_ in self.e.events))
    def test_no_manager_initially(self):
        self.e.obs=Observation(1,0,0,0,0,0,0,0)
        self.assertEqual(self.request(),202);self.tick();self.stopped();self.tick(3000)
        self.assertEqual(self.e.events,[('prepare',2),('launch',2)])
    def test_orphan_mounts(self):
        self.e.obs.shadow=0;self.assertEqual(self.request(),409)
    def test_respawn_in_delay(self):
        self.assertEqual(self.request(),202);self.tick();self.stopped();self.e.obs.shadow=1
        self.tick(3000);self.assertEqual(self.e.core.phase,6)
        self.assertFalse(any(k=='launch' for k,_ in self.e.events))
    def test_game_starts_in_delay(self):
        self.assertEqual(self.request(),202);self.tick();self.stopped();self.e.obs.game_busy=1
        self.tick(3000);self.assertEqual(self.e.core.phase,6)
    def test_scan_on_start_is_allowed(self):
        self.assertEqual(self.request(),202);self.tick();self.stopped();self.tick(3000)
        self.e.obs.kraken=self.e.obs.kraken_ready=self.e.obs.operation_busy=1
        self.tick();self.assertEqual(self.e.core.phase,5)
    def test_unidentified_startup_child_waits_without_relaunch(self):
        self.assertEqual(self.request(),202);self.tick();self.stopped();self.tick(3000)
        self.e.obs.known=0;self.tick();self.assertEqual(self.e.core.phase,4)
        self.e.obs.known=1;self.e.obs.kraken=self.e.obs.kraken_ready=1
        self.tick();self.assertEqual(self.e.core.phase,5)
        self.assertEqual(sum(k=='launch' for k,_ in self.e.events),1)
    def test_start_timeout_no_second_launch(self):
        self.assertEqual(self.request(),202);self.tick();self.stopped();self.tick(3000);self.tick(90001)
        self.assertEqual(self.e.core.phase,6)
        self.assertEqual(sum(k=='launch' for k,_ in self.e.events),1)
    def test_process_identity_zero_and_self(self):
        fn=self.e.lib.sk_process_kind
        fn.argtypes=[C.c_int,C.c_int,C.c_int,C.c_int,C.c_char_p,C.c_int]
        self.assertEqual(fn(0,164,0,0,b'kernel',-1),0)
        self.assertEqual(fn(164,164,0,164,b'payload.elf',2),0)
        self.assertEqual(fn(89,164,0,89,b'payload.elf',-1),2)
        self.assertEqual(fn(90,164,0,0,b'nanodns.elf',-1),0)
        self.assertEqual(fn(170,164,0,0,b'payload.elf',1),1)
if __name__=='__main__':unittest.main(verbosity=2)
