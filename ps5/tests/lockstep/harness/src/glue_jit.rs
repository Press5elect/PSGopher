// The candidate's RSP recompiler (PSGopher's RSP Recompiler mode, ParaLLEl-RSP) in the RSP unit
// test: the same state and instruction as Unit::exec, with a break after it, run as a task in the
// recompiled code (rsp_parallel::unit_recompiled). Included in the candidate's glue only.
//
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
impl Unit {
    /// None when the candidate was built without the recompiler
    pub fn exec_recompiled(&mut self, st: &RspState, pc: u32) -> Option<RspState> {
        let d = &mut self.d;
        let r = &mut d.rsp.cpu;
        r.gpr = st.gpr;
        r.vpr = st.vpr.map(to_m);
        r.accl = to_m(st.acc[0]);
        r.accm = to_m(st.acc[1]);
        r.acch = to_m(st.acc[2]);
        r.vcol = to_m(st.flags[0]);
        r.vcoh = to_m(st.flags[1]);
        r.vccl = to_m(st.flags[2]);
        r.vcch = to_m(st.flags[3]);
        r.vce = to_m(st.flags[4]);
        r.divin = st.div.0;
        r.divout = st.div.1;
        r.divdp = st.div.2;
        r.branch_state.state = gcore::device::cpu::State::Step;
        r.broken = false;
        d.rsp.mem.copy_from_slice(&st.mem[..]);
        d.rsp.regs2[gcore::device::rsp_interface::SP_PC_REG] = pc;
        d.rsp.regs[gcore::device::rsp_interface::SP_STATUS_REG] = 0;
        d.rsp.task = Default::default();
        if !gcore::device::rsp_parallel::unit_recompiled(d) {
            return None;
        }
        let r = &d.rsp.cpu;
        let mut mem = Box::new([0u8; 0x2000]);
        mem.copy_from_slice(&d.rsp.mem);
        Some(RspState {
            gpr: r.gpr,
            vpr: r.vpr.map(m),
            acc: [m(r.accl), m(r.accm), m(r.acch)],
            flags: [m(r.vcol), m(r.vcoh), m(r.vccl), m(r.vcch), m(r.vce)],
            div: (r.divin, r.divout, r.divdp),
            mem,
            decode_imem: false,
            decode: 0,
            branch: (0, 0),
            broken: false,
        })
    }
}
