/**
 * Classical sequential linear search baseline with explicit first-match query counting.
 */
export class LinearSearch {
  constructor() {
    this.queryCount = 0;
  }

  search(searchSpace) {
    const n = searchSpace.getSize();
    let queriesPerformed = 0;

    for (let index = 0; index < n; index += 1) {
      queriesPerformed += 1;
      this.queryCount += 1;
      if (searchSpace.isTarget(index)) {
        return { found: true, foundIndex: index, queriesPerformed };
      }
    }

    return { found: false, foundIndex: null, queriesPerformed };
  }

  getQueryCount() {
    return this.queryCount;
  }

  resetQueryCount() {
    this.queryCount = 0;
  }
}
