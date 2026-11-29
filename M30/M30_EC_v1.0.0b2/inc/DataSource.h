/*
 *     ____  ________     ___                __
 *    / __ \/  _/ __ \   /   |  ____  ____ _/ /_  ______  ___  __________
 *   / /_/ // // / / /  / /| | / __ \/ __ `/ / / / /_  / / _ \/ ___/ ___/
 *  / ____// // /_/ /  / ___ |/ / / / /_/ / / /_/ / / /_/  __/ /  (__  )
 * /_/   /___/_____/  /_/  |_/_/ /_/\__,_/_/\__, / /___/\___/_/  /____/
 *                                         /____/
 *
 * M30-EC Gas Detector Firmware
 *
 * File        : inc/DataSource.h
 * Description : Sensor reading in ppm and sensor-fault check.
 * Author      : Jason Wang
 * Version     : see BuildConfig.h, section 4
 *
 * Copyright (c) 2026 PID Analyzers. All rights reserved.
 */
#pragma once

#include "AnalogSourceInput.h"
#include "GasManager.h"

class DataSource {
    GasManager* m_gasManager;
    AnalogSourceInput* m_analogSourceInput;

public:
    DataSource(GasManager* gasManager, AnalogSourceInput* analogSourceInput)
            : m_gasManager(gasManager), m_analogSourceInput(analogSourceInput)
    {
    }
    ~DataSource() = default;

    void readAllValues() const {
//        m_analogSourceInput->readAllValues();
    }

    uint16_t getRawMiliVolts() const
    {
        return m_analogSourceInput->getMiliVolts();
    }

    // Sensor/ADC fault: the detector reads exactly 0 mV (open circuit, dead
    // cell, ADC not answering) or sits at the top of the ADC's input range
    // (railed/saturated input, or a failed I2C read returning all 1s).
    bool isSensorFault() const
    {
        return adsMvIsFault(m_analogSourceInput->getMiliVolts());
    }

    uint16_t getRawMiliVolts_battery() const
    {
        return m_analogSourceInput->getMiliVolts_battery();
    }


    double getDoubleValue()
    {
        uint16_t miliVolts = m_analogSourceInput->getMiliVolts();
        return m_gasManager->calculateSLM(miliVolts / 1000.0);
    }

    double getCalibratedValue(int gasIndex) const {
        double rawValue = 0.0;
        switch (gasIndex) {
            case 0: rawValue = 1; break;
            case 1: rawValue = 2; break;
            case 2: rawValue = 3; break;
            case 3: rawValue = 4; break;
            default: return 0.0;
        }
        return rawValue;
    }

    double getSelectedGasValue() const {
        //int selectedGasIndex = m_gasManager->getSelectedGasIndex();  // Ensure this method is defined in GasManager
        return getCalibratedValue(1);
    }

    uint16_t getTemperature() const
    {
        return m_analogSourceInput->getTemperature();
    }

    uint16_t getHumidity() const
    {
        return m_analogSourceInput->getHumidity();
    }
};
