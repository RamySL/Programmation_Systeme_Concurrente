# Questions - TME 3 : Threads
Architecture ordinateur:


Instructions : copiez vos réponses dans ce fichier (sous la question correspondante). A la fin de la séance, commitez vos réponses.

## Question 1.

```
cd build-release && ./TME3 ../WarAndPeace.txt freqstd && ./TME3 ../WarAndPeace.txt freqstdf && ./TME3 ../WarAndPeace.txt freq && check.sh *.freq


traces pour les 3 modes, invocation a check qui ne rapporte pas d'erreur

ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ./TME3
Preparing to parse ../WarAndPeace.txt (mode=freqstd N=4), containing 3235342 bytes
Total runtime (wall clock) : 133 ms
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ make
[ 33%] Building CXX object CMakeFiles/TME3.dir/src/main.cpp.o
[ 66%] Linking CXX executable TME3
lto-wrapper: warning: using serial compilation of 3 LTRANS jobs
lto-wrapper: note: see the ‘-flto’ option documentation for more information
[100%] Built target TME3
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ./TME3
Preparing to parse ../WarAndPeace.txt (mode=freqstdf N=4), containing 3235342 bytes
Total runtime (wall clock) : 126 ms
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ make
[ 33%] Building CXX object CMakeFiles/TME3.dir/src/main.cpp.o
[ 66%] Linking CXX executable TME3
lto-wrapper: warning: using serial compilation of 3 LTRANS jobs
lto-wrapper: note: see the ‘-flto’ option documentation for more information
[100%] Built target TME3
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ./TME3
Preparing to parse ../WarAndPeace.txt (mode=freq N=4), containing 3235342 bytes
Total runtime (wall clock) : 138 ms
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ls
CMakeCache.txt  CMakeFiles  Makefile  TME3  cmake_install.cmake  freq.freq  freqstd.freq  freqstdf.freq
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ../check.sh *.freq
All files are identical
```

## Question 2.

start vaut 0

end vaut file_size

Code des lambdas :
```
freqstdf
[&](const std::string& word) {
                        total_words++;
                        um[word]++;
                }
freq
[&](const std::string& word) {
        total_words++;
        hm.incrementFrequency(word);
}
```

Accès identifiés : Dans les deux on accède à toutes les variables de l'environnement en référence

## Question 3.

Continuez de compléter ce fichier avec vos traces et réponses.

Le temps d'execution pour le mode partition 

'''
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ./TME3
Preparing to parse ../WarAndPeace.txt (mode=partition N=4), containing 3235342 bytes
Total runtime (wall clock) : 121 ms
'''

## Question 4.

Les résultats sont faux, déja on a un seg fault
'''
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ./TME3
Preparing to parse ../WarAndPeace.txt (mode=mt_naive N=4), containing 3235342 bytes
Segmentation fault (core dumped)
'''

Et le shell de comparaison revoi
'''
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ../check.sh *.freq
Files freq.freq and mt_naive.freq differ
Files freqstd.freq and mt_naive.freq differ
Files freqstdf.freq and mt_naive.freq differ
Files mt_naive.freq and partition.freq differ
'''

En commentant la boucle de join on a : 
'''
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ./TME3
Preparing to parse ../WarAndPeace.txt (mode=mt_naive N=4), containing 3235342 bytes
terminate called without an active exception
Aborted (core dumped)
'''
Parceque si le main termine avant les threads les threads travaillent avec des ressources désalouées

## Question 6
On a toujours des erreurs de mémoires, parceque on est toujours pas atomic sur les accès au map.
Mais vu que le compte est atomic il est censé être bon mais mon programme n'arrive pas jusqu'à la génération du fichier

## Question 8 
Le fichier généré est correcte mais les performances reste identiques  

'''
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ../check.sh *.freq
Files freq.freq and mt_naive.freq differ
Files freqstd.freq and mt_naive.freq differ
Files freqstdf.freq and mt_naive.freq differ
Files mt_mutex.freq and mt_naive.freq differ
Files mt_naive.freq and partition.freq differ
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ rm mt_naive.freq
ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ../check.sh *.freq
All files are identical
'''

'''

ramy@Ramy:~/M1/PSCR/PSCR-TME/TME3/build-release$ ./TME3
Preparing to parse ../WarAndPeace.txt (mode=mt_mutex N=4), containing 3235342 bytes
Total runtime (wall clock) : 138 ms

'''

...


