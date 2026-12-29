/**
 * RFC 4180 CSV serializer and browser download helper for experiment records.
 */
export class CSVExporter {
  static escapeField(value) {
    const str = String(value ?? '');
    if (/[",\n\r]/.test(str)) {
      return `"${str.replace(/"/g, '""')}"`;
    }
    return str;
  }

  static getHeaderRow() {
    return [
      'experiment_name',
      'qubits',
      'search_space_size',
      'marked_targets',
      'grover_iteration',
      'theoretical_success_probability',
      'simulated_success_probability',
      'grover_oracle_queries',
      'classical_query_count',
      'simulator_work_units',
      'measurement_trials',
      'successful_measurements',
      'empirical_success_rate',
      'notes',
    ].join(',');
  }

  static toCSV(records, precision = 10) {
    const lines = [CSVExporter.getHeaderRow()];
    for (const r of records) {
      lines.push(
        [
          CSVExporter.escapeField(r.experimentName),
          r.qubits,
          r.searchSpaceSize,
          r.markedTargets,
          r.groverIteration,
          r.theoreticalSuccessProbability.toFixed(precision),
          r.simulatedSuccessProbability.toFixed(precision),
          r.groverOracleQueries,
          r.classicalQueryCount,
          r.simulatorWorkUnits,
          r.measurementTrials,
          r.successfulMeasurements,
          r.empiricalSuccessRate.toFixed(precision),
          CSVExporter.escapeField(r.notes),
        ].join(',')
      );
    }
    return `${lines.join('\n')}\n`;
  }

  static downloadCSV(filename, records) {
    const csvContent = CSVExporter.toCSV(records);
    const blob = new Blob([csvContent], { type: 'text/csv;charset=utf-8;' });
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = filename;
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
    URL.revokeObjectURL(url);
  }
}
