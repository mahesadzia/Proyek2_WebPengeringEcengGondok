<?php

namespace App\Http\Controllers;

use App\Models\Batch;
use App\Models\SensorReading; // Sesuaikan dengan nama Model di $batch->sensorReadings()
use Carbon\Carbon;
use Illuminate\Http\Request;

class BatchController extends Controller
{
    public function index()
    {
        // Urut alami: BCH1, BCH2, ..., BCH10
        $batches = Batch::all()->sortBy('nama', SORT_NATURAL)->values();

        $recentSensors = SensorReading::latest()->take(10)->get();
        $latestSensor = $recentSensors->first();

        return view('batches.index', compact('batches', 'latestSensor', 'recentSensors'));
    }

    public function show(Batch $batch)
    {
        $readings = $batch->sensorReadings()
            ->latest()
            ->take(20)
            ->get();

        $latestReading = $readings->first();

        return view('batches.show', [
            'batch'         => $batch,
            'latestReading' => $latestReading,
            'readings'      => $readings,
            'latestSensor'  => $latestReading,
            'recentSensors' => $readings,
        ]);
    }
}