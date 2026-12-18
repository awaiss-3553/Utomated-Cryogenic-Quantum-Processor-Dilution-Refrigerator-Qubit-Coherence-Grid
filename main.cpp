#include <iostream>
#include <string>
#include <iomanip>
#include <exception>

using namespace std;

class DecoherenceSurgeException : public exception {
private:
    string faultAlert;

public:
    DecoherenceSurgeException(string alert) : faultAlert(alert) {}

    const char* what() const noexcept override {
        return faultAlert.c_str();
    }
};

template <typename T>
class CoherenceWindow {
private:
    T timingsMicroSec[3];
    int count;

public:
    CoherenceWindow() : count(0) {}

    void logCoherence(T val) {
        if (count < 3) {
            timingsMicroSec[count++] = val;
        }
    }

    T getPeakCoherence() const {
        if (count == 0) {
            return 0;
        }
        T peak = timingsMicroSec[0];
        for (int i = 1; i < count; i++) {
            if (timingsMicroSec[i] > peak) {
                peak = timingsMicroSec[i];
            }
        }
        return peak;
    }
};

class MicrowaveControlRack {
private:
    string rackID;
    double pulseJitterPs;

public:
    MicrowaveControlRack(string id, double jitter) : rackID(id), pulseJitterPs(jitter) {}

    void reportSignalSync() const {
        cout << "Driven by Arbitrary Waveform Rack [" << rackID << "] (Timing Jitter: "
             << fixed << setprecision(2) << pulseJitterPs << " ps)." << endl;
    }
};

class PulseTubeCryocooler {
private:
    double mixingChamberMilliKelvin;

public:
    PulseTubeCryocooler(double tempMK) : mixingChamberMilliKelvin(tempMK) {}

    void verifyDilutionStage() const {
        if (mixingChamberMilliKelvin > 20.0) {
            throw DecoherenceSurgeException("THERMAL NOISE FAULT: Mixing chamber exceeded 20.0 mK cryogenic limit.");
        }
        cout << "Helium-3/Helium-4 dilution stage stabilized at " << fixed << setprecision(1)
             << mixingChamberMilliKelvin << " mK." << endl;
    }
};

class QuantumProcessingNode {
protected:
    string qpuID;
    bool microwaveGatesActive;

public:
    static int activeQPUs;

    QuantumProcessingNode(string id) : qpuID(id), microwaveGatesActive(true) {
        activeQPUs++;
    }

    virtual ~QuantumProcessingNode() {
        activeQPUs--;
    }

    virtual void executeCalibrationSweep() = 0;

    friend class QuantumCalibrationAuditor;

    friend ostream& operator<<(ostream& out, const QuantumProcessingNode& node) {
        out << "[QPU Node: " << node.qpuID << " | Gates: " << (node.microwaveGatesActive ? "COHERENT" : "GROUNDED") << "]";
        return out;
    }
};

int QuantumProcessingNode::activeQPUs = 0;

class TransmonArrayModule : virtual public QuantumProcessingNode {
protected:
    double gateFidelityPct;

public:
    TransmonArrayModule(string id, double fidelity) : QuantumProcessingNode(id), gateFidelityPct(fidelity) {}

    void checkTwoQubitGates() {
        if (gateFidelityPct < 99.2) {
            throw DecoherenceSurgeException("FIDELITY DEGRADATION: Cross-resonance gate fidelity below 99.2% threshold.");
        }
        cout << "Superconducting transmon array [" << qpuID << "] two-qubit fidelity: " << gateFidelityPct << "%." << endl;
    }
};

class FluxShieldingModule : virtual public QuantumProcessingNode {
protected:
    double strayFieldNanoTesla;

public:
    FluxShieldingModule(string id, double field) : QuantumProcessingNode(id), strayFieldNanoTesla(field) {}

    void verifyMuMetalShield() {
        cout << "Cryoperm magnetic shield [" << qpuID << "] residual flux: " << strayFieldNanoTesla << " nT." << endl;
    }
};

class SuperconductingQuantumComputer : public TransmonArrayModule, public FluxShieldingModule {
private:
    PulseTubeCryocooler cryostat;
    MicrowaveControlRack* controlRack;
    CoherenceWindow<double> t1RelaxationLog;
    int physicalQubitCount;

public:
    SuperconductingQuantumComputer(string id, double fidelity, double strayNT, double tempMK, MicrowaveControlRack* rack, int qubits)
        : QuantumProcessingNode(id),
          TransmonArrayModule(id, fidelity),
          FluxShieldingModule(id, strayNT),
          cryostat(tempMK),
          controlRack(rack),
          physicalQubitCount(qubits) {
        t1RelaxationLog.logCoherence(245.5);
        t1RelaxationLog.logCoherence(268.0);
        t1RelaxationLog.logCoherence(254.2);
    }

    ~SuperconductingQuantumComputer() {
        cout << "QPU " << qpuID << " microwave lines attenuated and cryostat isolated." << endl;
    }

    bool operator>(const SuperconductingQuantumComputer& other) const {
        return this->physicalQubitCount > other.physicalQubitCount;
    }

    void executeCalibrationSweep() override {
        cout << "\n--- Quantum Cryostat & QPU Telemetry: " << *this << " ---" << endl;
        if (controlRack != nullptr) {
            controlRack->reportSignalSync();
        }
        cryostat.verifyDilutionStage();
        checkTwoQubitGates();
        verifyMuMetalShield();
        cout << "Peak Qubit T1 Relaxation Time: " << fixed << setprecision(1) << t1RelaxationLog.getPeakCoherence() << " us" << endl;
        cout << "Active Physical Qubits: " << physicalQubitCount << endl;
    }
};

class QuantumCalibrationAuditor {
public:
    void groundReadoutResonators(QuantumProcessingNode& node) {
        node.microwaveGatesActive = false;
        cout << "Calibration Auditor Override -> Readout resonators grounded on " << node.qpuID << endl;
    }
};

int main() {
    MicrowaveControlRack roomTempRack("AWG-RACK-ZURICH-01", 0.45);

    SuperconductingQuantumComputer* qpuAlpha = new SuperconductingQuantumComputer("SYCAMORE-CRYO-A", 99.65, 1.2, 12.5, &roomTempRack, 127);
    SuperconductingQuantumComputer* qpuBeta = new SuperconductingQuantumComputer("CONDOR-CRYO-B", 98.80, 1.8, 14.0, &roomTempRack, 433);

    QuantumProcessingNode* quantumCluster[2] = { qpuAlpha, qpuBeta };

    for (int i = 0; i < 2; i++) {
        try {
            quantumCluster[i]->executeCalibrationSweep();
        } catch (const DecoherenceSurgeException& e) {
            cout << "EXCEPTION CAUGHT -> " << e.what() << endl;
        }
    }

    if (*qpuBeta > *qpuAlpha) {
        cout << "\nScale Benchmark: CONDOR-CRYO-B packs higher physical qubit density." << endl;
    }

    QuantumCalibrationAuditor auditor;
    auditor.groundReadoutResonators(*qpuAlpha);

    cout << "\nActive Quantum Nodes: " << QuantumProcessingNode::activeQPUs << endl;

    for (int i = 0; i < 2; i++) {
        delete quantumCluster[i];
    }

    cout << "Active Nodes After Warm-Up: " << QuantumProcessingNode::activeQPUs << endl;

    return 0;
}
